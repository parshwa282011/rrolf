// The native renderer (iOS, macOS): the same drawing calls as the canvas of the web build
// (Renderer/Wasm.c), drawn with CoreGraphics and CoreText. Every rr_renderer owns a bitmap;
// the main one is shown by the app, the others are the sprite sheets and caches the game draws
// into once and copies from.
//
// How the canvas is matched:
//  - the user space of every bitmap is in pixels with y down (the context is flipped once, when
//    the bitmap is made), like a canvas
//  - a canvas path is made in pixels at the time the points are added (the transform of that
//    moment is applied then), and it stays after fill() and stroke(): CoreGraphics throws its
//    own path away when it fills, so the path is kept here and handed over for every fill
//  - the line width is scaled by the transform of the moment of the stroke
//  - save() / restore() also bring back the line width and the text settings
// Licensed like the rest of the game (AGPL-3.0, see the other files).

#include <Client/Renderer/Renderer.h>

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <CoreFoundation/CoreFoundation.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>

#include <Shared/Utilities.h>

uint8_t g_poor_eqm = 0;

static CGColorSpaceRef color_space(void)
{
    static CGColorSpaceRef space = NULL;
    if (space == NULL)
        space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    return space;
}

#define CTX(this) ((CGContextRef)(this)->ctx)

// the transform of the game (a, b, e, c, d, f in canvas order) as a CoreGraphics one
static CGAffineTransform matrix_of(struct rr_renderer *this)
{
    float *m = this->state.transform_matrix;
    return CGAffineTransformMake(m[0], m[1], m[3], m[4], m[2], m[5]);
}

static float scale_of(struct rr_renderer *this)
{
    float *m = this->state.transform_matrix;
    float det = fabsf(m[0] * m[4] - m[1] * m[3]);
    return sqrtf(det);
}

static void make_context(struct rr_renderer *this, uint32_t w, uint32_t h)
{
    if (this->ctx != NULL)
        CGContextRelease(CTX(this));
    if (this->image != NULL)
        CGImageRelease((CGImageRef)this->image);
    this->image = NULL;
    this->image_dirty = 1;
    if (w < 1)
        w = 1;
    if (h < 1)
        h = 1;
    CGContextRef ctx = CGBitmapContextCreate(
        NULL, w, h, 8, 0, color_space(),
        kCGImageAlphaPremultipliedFirst | kCGBitmapByteOrder32Little);
    this->ctx = ctx;
    if (ctx == NULL)
        return;
    // y down, origin at the top left
    CGContextTranslateCTM(ctx, 0, h);
    CGContextScaleCTM(ctx, 1, -1);
    CGContextSetInterpolationQuality(ctx, kCGInterpolationHigh);
    // text: exact advances (a canvas places letters at fractions of a pixel; rounding them makes a
    // line wider than the width the game measured), plain grey smoothing
    CGContextSetAllowsFontSubpixelPositioning(ctx, true);
    CGContextSetShouldSubpixelPositionFonts(ctx, true);
    CGContextSetAllowsFontSubpixelQuantization(ctx, false);
    CGContextSetShouldSubpixelQuantizeFonts(ctx, false);
    CGContextSetShouldSmoothFonts(ctx, false);
    CGContextSetAllowsAntialiasing(ctx, true);
    CGContextSetShouldAntialias(ctx, true);
    CGContextSetLineCap(ctx, kCGLineCapButt);
    CGContextSetLineJoin(ctx, kCGLineJoinMiter);
    CGContextSetRGBFillColor(ctx, 0, 0, 0, 1);
    CGContextSetRGBStrokeColor(ctx, 0, 0, 0, 1);
    this->line_width = 1;
    this->text_size = 10;
    this->text_align = 0;
    this->text_baseline = 0;
    this->saved_count = 0;
}

void rr_renderer_init(struct rr_renderer *this)
{
    memset(this, 0, sizeof(*this));
    this->ui_boost = 1;
    this->state.transform_matrix[0] = 1;
    this->state.transform_matrix[4] = 1;
    this->line_width = 1;
    this->text_size = 10;
    this->path = CGPathCreateMutable();
}

void rr_renderer_set_dimensions(struct rr_renderer *this, float w, float h)
{
    this->width = w;
    this->height = h;
    make_context(this, (uint32_t)w, (uint32_t)h);
}

// what the app shows after a frame: the bitmap of the main renderer, as a picture the
// caller owns (release it with CGImageRelease)
void *rr_renderer_copy_image(struct rr_renderer *this)
{
    if (this->ctx == NULL)
        return NULL;
    return CGBitmapContextCreateImage(CTX(this));
}

void rr_renderer_clear(struct rr_renderer *this)
{
    if (this->ctx == NULL)
        return;
    CGContextSaveGState(CTX(this));
    CGContextSetBlendMode(CTX(this), kCGBlendModeCopy);
    CGContextSetRGBFillColor(CTX(this), 0, 0, 0, 0);
    CGContextFillRect(CTX(this), CGRectMake(0, 0, this->width, this->height));
    CGContextRestoreGState(CTX(this));
    this->image_dirty = 1;
}

// ---------------------------------------------------------------- colors

static void mix_color(struct rr_renderer *this, uint32_t c, float *r, float *g,
                      float *b, float *a)
{
    float amount = this->state.filter.amount;
    uint32_t fc = this->state.filter.color;
    *r = rr_fclamp(
             (((c >> 16) & 255) * (1 - amount) + ((fc >> 16) & 255) * amount),
             0, 255) / 255.0f;
    *g = rr_fclamp(
             (((c >> 8) & 255) * (1 - amount) + ((fc >> 8) & 255) * amount), 0,
             255) / 255.0f;
    *b = rr_fclamp(
             (((c >> 0) & 255) * (1 - amount) + ((fc >> 0) & 255) * amount), 0,
             255) / 255.0f;
    *a = (float)(c >> 24) / 255.0f;
}

void rr_renderer_set_fill(struct rr_renderer *this, uint32_t c)
{
    if (this->ctx == NULL)
        return;
    float r, g, b, a;
    mix_color(this, c, &r, &g, &b, &a);
    CGContextSetRGBFillColor(CTX(this), r, g, b, a);
}

void rr_renderer_set_stroke(struct rr_renderer *this, uint32_t c)
{
    if (this->ctx == NULL)
        return;
    float r, g, b, a;
    mix_color(this, c, &r, &g, &b, &a);
    CGContextSetRGBStrokeColor(CTX(this), r, g, b, a);
}

void rr_renderer_set_line_width(struct rr_renderer *this, float w)
{
    this->line_width = w;
}

void rr_renderer_set_text_size(struct rr_renderer *this, float s)
{
    this->text_size = s;
}

void rr_renderer_set_global_alpha(struct rr_renderer *this, float a)
{
    this->state.global_alpha = a;
    if (this->ctx != NULL)
        CGContextSetAlpha(CTX(this), a);
}

void rr_renderer_set_line_cap(struct rr_renderer *this, uint8_t l)
{
    if (this->ctx == NULL)
        return;
    // 0 butt, 1 round, 2 square: the numbers CoreGraphics has too
    if (l <= 2)
        CGContextSetLineCap(CTX(this), (CGLineCap)l);
}

void rr_renderer_set_line_join(struct rr_renderer *this, uint8_t l)
{
    if (this->ctx == NULL)
        return;
    // here 0 bevel, 1 round, 2 miter
    if (l == 0)
        CGContextSetLineJoin(CTX(this), kCGLineJoinBevel);
    else if (l == 1)
        CGContextSetLineJoin(CTX(this), kCGLineJoinRound);
    else if (l == 2)
        CGContextSetLineJoin(CTX(this), kCGLineJoinMiter);
}

void rr_renderer_set_text_align(struct rr_renderer *this, uint8_t l)
{
    this->text_align = l;
}

void rr_renderer_set_text_baseline(struct rr_renderer *this, uint8_t l)
{
    this->text_baseline = l;
}

void rr_renderer_update_transform(struct rr_renderer *this)
{
    // the transform is read when something is drawn
    this->matrix_moddified = 1;
}

void rr_renderer_set_global_composite_operation(struct rr_renderer *this,
                                                uint8_t o)
{
    if (this->ctx == NULL)
        return;
    if (o == 0)
        CGContextSetBlendMode(CTX(this), kCGBlendModeNormal);
    else if (o == 1)
        CGContextSetBlendMode(CTX(this), kCGBlendModeDestinationOut);
}

void rr_renderer_save(struct rr_renderer *this)
{
    if (this->ctx == NULL)
        return;
    CGContextSaveGState(CTX(this));
    if (this->saved_count < 32)
    {
        this->saved[this->saved_count].line_width = this->line_width;
        this->saved[this->saved_count].text_size = this->text_size;
        this->saved[this->saved_count].text_align = this->text_align;
        this->saved[this->saved_count].text_baseline = this->text_baseline;
    }
    ++this->saved_count;
}

void rr_renderer_restore(struct rr_renderer *this)
{
    if (this->ctx == NULL || this->saved_count == 0)
        return;
    CGContextRestoreGState(CTX(this));
    --this->saved_count;
    if (this->saved_count < 32)
    {
        this->line_width = this->saved[this->saved_count].line_width;
        this->text_size = this->saved[this->saved_count].text_size;
        this->text_align = this->saved[this->saved_count].text_align;
        this->text_baseline = this->saved[this->saved_count].text_baseline;
    }
}

// ----------------------------------------------------------------- paths

#define PATH(this) ((CGMutablePathRef)(this)->path)

void rr_renderer_begin_path(struct rr_renderer *this)
{
    if (this->path != NULL)
        CGPathRelease(PATH(this));
    this->path = CGPathCreateMutable();
}

void rr_renderer_move_to(struct rr_renderer *this, float x, float y)
{
    CGAffineTransform t = matrix_of(this);
    CGPathMoveToPoint(PATH(this), &t, x, y);
}

void rr_renderer_line_to(struct rr_renderer *this, float x, float y)
{
    CGAffineTransform t = matrix_of(this);
    if (CGPathIsEmpty(PATH(this)))
        CGPathMoveToPoint(PATH(this), &t, x, y);
    else
        CGPathAddLineToPoint(PATH(this), &t, x, y);
}

void rr_renderer_quadratic_curve_to(struct rr_renderer *this, float x1,
                                    float y1, float x, float y)
{
    CGAffineTransform t = matrix_of(this);
    if (CGPathIsEmpty(PATH(this)))
        CGPathMoveToPoint(PATH(this), &t, x1, y1);
    CGPathAddQuadCurveToPoint(PATH(this), &t, x1, y1, x, y);
}

void rr_renderer_bezier_curve_to(struct rr_renderer *this, float x1, float y1,
                                 float x2, float y2, float x, float y)
{
    CGAffineTransform t = matrix_of(this);
    if (CGPathIsEmpty(PATH(this)))
        CGPathMoveToPoint(PATH(this), &t, x1, y1);
    CGPathAddCurveToPoint(PATH(this), &t, x1, y1, x2, y2, x, y);
}

// an arc of an ellipse the way canvas draws it: a line from where the path is to the start,
// angles grow clockwise on the screen (y points down), `ccw` goes the other way round
static void add_arc(struct rr_renderer *this, float cx, float cy, float rx,
                    float ry, float sa, float ea, uint8_t ccw)
{
    CGAffineTransform t = matrix_of(this);
    float const two_pi = 6.283185307179586f;
    float delta;
    if (!ccw)
    {
        if (ea - sa >= two_pi)
            delta = two_pi;
        else
        {
            delta = fmodf(ea - sa, two_pi);
            if (delta < 0)
                delta += two_pi;
        }
    }
    else
    {
        if (sa - ea >= two_pi)
            delta = -two_pi;
        else
        {
            delta = fmodf(sa - ea, two_pi);
            if (delta < 0)
                delta += two_pi;
            delta = -delta;
        }
    }
    float sx = cx + rx * cosf(sa);
    float sy = cy + ry * sinf(sa);
    if (CGPathIsEmpty(PATH(this)))
        CGPathMoveToPoint(PATH(this), &t, sx, sy);
    else
        CGPathAddLineToPoint(PATH(this), &t, sx, sy);
    if (delta == 0)
        return;
    int segments = (int)ceilf(fabsf(delta) / 1.5707963267948966f);
    if (segments < 1)
        segments = 1;
    float step = delta / segments;
    float k = 4.0f / 3.0f * tanf(step / 4);
    float a0 = sa;
    for (int i = 0; i < segments; ++i)
    {
        float a1 = a0 + step;
        float c0 = cosf(a0), s0 = sinf(a0), c1 = cosf(a1), s1 = sinf(a1);
        CGPathAddCurveToPoint(
            PATH(this), &t, cx + rx * (c0 - k * s0), cy + ry * (s0 + k * c0),
            cx + rx * (c1 + k * s1), cy + ry * (s1 - k * c1), cx + rx * c1,
            cy + ry * s1);
        a0 = a1;
    }
}

void rr_renderer_partial_arc(struct rr_renderer *this, float x, float y,
                             float r, float sa, float ea, uint8_t ccw)
{
    add_arc(this, x, y, r, r, sa, ea, ccw);
}

void rr_renderer_ellipse(struct rr_renderer *this, float x, float y, float rx,
                         float ry)
{
    add_arc(this, x, y, rx, ry, 0, 6.283185307179586f, 0);
}

void rr_renderer_rect(struct rr_renderer *this, float x, float y, float w,
                      float h)
{
    CGAffineTransform t = matrix_of(this);
    CGPathAddRect(PATH(this), &t, CGRectMake(x, y, w, h));
}

// ----------------------------------------------------------------- paint

void rr_renderer_fill(struct rr_renderer *this)
{
    if (this->ctx == NULL)
        return;
    CGContextAddPath(CTX(this), PATH(this));
    CGContextFillPath(CTX(this));
    this->image_dirty = 1;
}

void rr_renderer_stroke(struct rr_renderer *this)
{
    if (this->ctx == NULL)
        return;
    CGContextSetLineWidth(CTX(this), this->line_width * scale_of(this));
    CGContextAddPath(CTX(this), PATH(this));
    CGContextStrokePath(CTX(this));
    this->image_dirty = 1;
}

void rr_renderer_clip(struct rr_renderer *this)
{
    if (this->ctx == NULL)
        return;
    CGContextAddPath(CTX(this), PATH(this));
    CGContextClip(CTX(this));
}

void rr_renderer_clip2(struct rr_renderer *this)
{
    if (this->ctx == NULL)
        return;
    CGContextAddPath(CTX(this), PATH(this));
    CGContextEOClip(CTX(this));
}

void rr_renderer_fill_rect(struct rr_renderer *this, float x, float y, float w,
                           float h)
{
    if (this->ctx == NULL)
        return;
    CGAffineTransform t = matrix_of(this);
    CGMutablePathRef path = CGPathCreateMutable();
    CGPathAddRect(path, &t, CGRectMake(x, y, w, h));
    CGContextAddPath(CTX(this), path);
    CGContextFillPath(CTX(this));
    CGPathRelease(path);
    this->image_dirty = 1;
}

void rr_renderer_stroke_rect(struct rr_renderer *this, float x, float y,
                             float w, float h)
{
    if (this->ctx == NULL)
        return;
    CGAffineTransform t = matrix_of(this);
    CGMutablePathRef path = CGPathCreateMutable();
    CGPathAddRect(path, &t, CGRectMake(x, y, w, h));
    CGContextSetLineWidth(CTX(this), this->line_width * scale_of(this));
    CGContextAddPath(CTX(this), path);
    CGContextStrokePath(CTX(this));
    CGPathRelease(path);
    this->image_dirty = 1;
}

// --------------------------------------------------------------- images

static CGImageRef image_of(struct rr_renderer *this)
{
    if (this->ctx == NULL)
        return NULL;
    if (this->image == NULL || this->image_dirty)
    {
        if (this->image != NULL)
            CGImageRelease((CGImageRef)this->image);
        this->image = CGBitmapContextCreateImage(CTX(this));
        this->image_dirty = 0;
    }
    return (CGImageRef)this->image;
}

void rr_renderer_draw_clipped_image(struct rr_renderer *this,
                                    struct rr_renderer *image, float sx,
                                    float sy, float sw, float sh, float dx,
                                    float dy)
{
    if (this->ctx == NULL || image == this)
        return;
    CGImageRef source = image_of(image);
    if (source == NULL)
        return;
    CGImageRef part = CGImageCreateWithImageInRect(
        source, CGRectMake(sx - sw / 2, sy - sh / 2, sw, sh));
    if (part == NULL)
        return;
    CGContextRef ctx = CTX(this);
    CGContextSaveGState(ctx);
    CGContextConcatCTM(ctx, matrix_of(this));
    // the picture is upright in a context whose y goes up: turn it over around its own box
    CGContextTranslateCTM(ctx, dx - sw / 2, dy - sh / 2 + sh);
    CGContextScaleCTM(ctx, 1, -1);
    CGContextDrawImage(ctx, CGRectMake(0, 0, sw, sh), part);
    CGContextRestoreGState(ctx);
    CGImageRelease(part);
    this->image_dirty = 1;
}

void rr_renderer_draw_translated_image(struct rr_renderer *this,
                                       struct rr_renderer *image, float x,
                                       float y)
{
    rr_renderer_draw_clipped_image(this, image, image->width / 2,
                                   image->height / 2, image->width,
                                   image->height, x, y);
}

void rr_renderer_draw_image(struct rr_renderer *this, struct rr_renderer *image)
{
    rr_renderer_draw_translated_image(this, image, 0, 0);
}

// (not used by the game)
void rr_renderer_draw_svg(struct rr_renderer *this, char *svg, float x,
                          float y)
{
}

// ------------------------------------------------------------------ text

static CFStringRef const font_name = CFSTR("Ubuntu-Bold");

// the game's font, shipped as a file (Client/public/fonts/Ubuntu-Bold.ttf): the app tells
// where it is. Without it the system font is used, only for testing
void rr_renderer_register_font(char const *path)
{
    CFStringRef string = CFStringCreateWithCString(NULL, path, kCFStringEncodingUTF8);
    CFURLRef url = CFURLCreateWithFileSystemPath(NULL, string, kCFURLPOSIXPathStyle, false);
    CTFontManagerRegisterFontsForURL(url, kCTFontManagerScopeProcess, NULL);
    CFRelease(url);
    CFRelease(string);
}

static CTFontRef font_of_size(float size)
{
    // a few of the sizes the game asks for, kept
    static struct
    {
        int key;
        CTFontRef font;
    } cache[64];
    static uint32_t next = 0;
    int key = (int)(size * 20 + 0.5f);
    for (uint32_t i = 0; i < 64; ++i)
        if (cache[i].font != NULL && cache[i].key == key)
            return cache[i].font;
    CTFontRef font = CTFontCreateWithName(font_name, size, NULL);
    uint32_t slot = next++ & 63;
    if (cache[slot].font != NULL)
        CFRelease(cache[slot].font);
    cache[slot].key = key;
    cache[slot].font = font;
    return font;
}

static CTLineRef line_of(char const *text, float size, CTFontRef *font_out)
{
    CTFontRef font = font_of_size(size);
    CFStringRef string =
        CFStringCreateWithCString(NULL, text, kCFStringEncodingUTF8);
    if (string == NULL)
        return NULL;
    CFTypeRef keys[2] = {kCTFontAttributeName,
                         kCTForegroundColorFromContextAttributeName};
    CFTypeRef values[2] = {font, kCFBooleanTrue};
    CFDictionaryRef attributes = CFDictionaryCreate(
        NULL, (void const **)keys, (void const **)values, 2,
        &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFAttributedStringRef attributed =
        CFAttributedStringCreate(NULL, string, attributes);
    CTLineRef line = CTLineCreateWithAttributedString(attributed);
    CFRelease(attributed);
    CFRelease(attributes);
    CFRelease(string);
    *font_out = font;
    return line;
}

#define poor_eqm                                                               \
    if (g_poor_eqm)                                                            \
    {                                                                          \
        if (c[0] == 0 || c[strlen(c) - 1] != ' ')                              \
            c = "poor eqm";                                                    \
        else                                                                   \
            c = "poor eqm ";                                                   \
    }

// the width of a text at size 1 (the game multiplies it by the size)
float rr_renderer_get_text_size(char const *c)
{
    // (a text that is not there yet is empty, as on the web)
    if (c == NULL)
        return 0;
    poor_eqm
    // widths are asked for all the time: the last ones are kept
    static struct
    {
        char text[48];
        float width;
        uint8_t used;
    } cache[256];
    size_t length = strlen(c);
    uint32_t hash = 5381;
    for (size_t i = 0; i < length; ++i)
        hash = hash * 33 + (uint8_t)c[i];
    uint32_t slot = hash & 255;
    if (length < sizeof cache[0].text && cache[slot].used &&
        strcmp(cache[slot].text, c) == 0)
        return cache[slot].width;
    CTFontRef font;
    CTLineRef line = line_of(c, 100, &font);
    if (line == NULL)
        return 0;
    float width = (float)CTLineGetTypographicBounds(line, NULL, NULL, NULL) / 100;
    CFRelease(line);
    if (length < sizeof cache[0].text)
    {
        memcpy(cache[slot].text, c, length + 1);
        cache[slot].width = width;
        cache[slot].used = 1;
    }
    return width;
}

static void draw_text(struct rr_renderer *this, char const *c, float x,
                      float y, uint8_t stroke)
{
    if (c == NULL)
        return;
    poor_eqm
    if (this->ctx == NULL || c[0] == 0)
        return;
    float *m = this->state.transform_matrix;
    // The usual case is a transform that only scales and moves: then the text is made at its
    // size on the screen (the letters are placed with exact advances, as the canvas does).
    // A turned text keeps the matrix.
    uint8_t plain = fabsf(m[1]) < 1e-4f && fabsf(m[3]) < 1e-4f &&
                    fabsf(m[0] - m[4]) < 1e-4f && m[0] > 0;
    float factor = plain ? m[0] : 1;
    CTFontRef font;
    CTLineRef line = line_of(c, this->text_size * factor, &font);
    if (line == NULL)
        return;
    double width = CTLineGetTypographicBounds(line, NULL, NULL, NULL);
    float ascent = (float)CTFontGetAscent(font);
    float descent = (float)CTFontGetDescent(font);
    // where the text starts, from the point the game gave: left, centre or right; top, the
    // middle or the bottom of the line
    float ox = this->text_align == 1 ? -(float)width / 2
               : this->text_align == 2 ? -(float)width
                                       : 0;
    float oy = this->text_baseline == 0   ? ascent
               : this->text_baseline == 1 ? (ascent - descent) / 2
                                          : -descent;
    CGContextRef ctx = CTX(this);
    CGContextSaveGState(ctx);
    // glyphs are made y up: turn them over, then put them where the game said
    CGAffineTransform text = CGAffineTransformMakeScale(1, -1);
    if (plain)
        text = CGAffineTransformConcat(
            text, CGAffineTransformMakeTranslation(m[0] * x + m[2] + ox,
                                                   m[4] * y + m[5] + oy));
    else
    {
        text = CGAffineTransformConcat(
            text, CGAffineTransformMakeTranslation(x + ox, y + oy));
        text = CGAffineTransformConcat(text, matrix_of(this));
    }
    CGContextSetTextMatrix(ctx, text);
    // (the position is in the matrix: SetTextPosition would replace it)
    if (stroke)
    {
        CGContextSetTextDrawingMode(ctx, kCGTextStroke);
        CGContextSetLineWidth(ctx, this->line_width * scale_of(this));
    }
    else
        CGContextSetTextDrawingMode(ctx, kCGTextFill);
    CTLineDraw(line, ctx);
    CGContextRestoreGState(ctx);
    CFRelease(line);
    this->image_dirty = 1;
}

void rr_renderer_fill_text(struct rr_renderer *this, char const *c, float x,
                           float y)
{
    draw_text(this, c, x, y, 0);
}

void rr_renderer_stroke_text(struct rr_renderer *this, char const *c, float x,
                             float y)
{
    draw_text(this, c, x, y, 1);
}

#undef poor_eqm

// the web build queues its drawing and runs the queue at the end of the frame; here every
// call draws at once
void rr_renderer_execute_instructions() {}
uint32_t rr_renderer_get_op_size() { return 0; }
void rr_renderer_reset_instruction_queue() {}
