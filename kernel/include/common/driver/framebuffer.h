#ifndef FRAMEBUFFER_H
#define FRAMEBUFFER_H

#include <stddef.h>
#include <stdint.h>

struct FramebufferRendererData;

enum FramebufferCapability {
    // Whether using ASCII mode is supported
    FBCAP_TEXT          = 1 << 0,

    // Whether drawing directly is supported
    FBCAP_GRAPHIC       = 1 << 1,

    // Whether using two buffer, one being rendered while the other are being filled with content, are supported
    FBCAP_DOUBLEBUFFER  = 1 << 2,

    // Whether hardware acceleration for the framebuffer is supported
    FBCAP_HWACCEL       = 1 << 3,

    // Whether redrawing the framebuffer partially instead of a full redraw is supported
    FBCAP_PARTIALUPDATE = 1 << 4,

    // Whether synchronizing the framebuffer update with the monitor/display refresh rate is supported
    FBCAP_VSYNC         = 1 << 5,

    // Whether drawing the cursor using the hardware is supported
    FBCAP_HWCURSOR      = 1 << 6,

    // Whether modifying the pallete directly is supported. Only useful for indexed pixel format
    FBCAP_PALLETECTRL   = 1 << 7
};

enum FramebufferPixelFormat {
    // 16 bit RGB format: 5 bits red, 6 bits green, 5 bits blue
    PXFMT_RGB565,

    // 24-bit RGB format: 8 bits per channel
    PXFMT_RGB888,

    // 32-bit RGBA format: 8 bits per channel + alpha channel
    PXFMT_RGBA8888,

    // 8-bit Indexed format
    PXFMT_INDEXED8,

    // 1-bit special format pixel: Black or White
    PXFMT_MONOCHROME
};

enum FramebufferType {
    // TEXT Graphics Mode: framebuffer type that only allows text (ASCII) rendering
    FB_TEXT,

    // VGA Graphics Mode: used when both VESA and GPU is not available
    FB_VGA,

    // VESA Graphics Mode: common in GPU
    FB_VESA,

    // GPU Graphics Mode: GPU native framebuffer mode
    FB_GPU,

    // CUSTOM Graphics Mode: Driver custom mode
    FB_CUSTOM
};

struct Framebuffer {
    // Capability that a framebuffer support
    uint32_t capabilities;

    // A framebuffer width
    size_t width;

    // A framebuffer height
    size_t height;

    // A framebuffer bytes per row
    size_t pitch;

    // A framebuffer pixel format
    enum FramebufferPixelFormat pixelFormat;

    // A framebuffer type
    enum FramebufferType type;

    // Opaque pointer to the framebuffer renderer data
    struct FramebufferRendererData *rendererData;
};

#endif