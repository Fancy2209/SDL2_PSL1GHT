/*
  Simple DirectMedia Layer
  Copyright (C) 1997-2024 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/
#include "../../SDL_internal.h"

#ifdef SDL_VIDEO_DRIVER_PSL1GHT

#include "../SDL_sysvideo.h"
#include "SDL_PSL1GHTframebuffer_c.h"
#include <rsx/rsx.h>
#include <unistd.h>

#define PSL1GHT_SURFACE "_SDL_PSL1GHTSurface"

// TODO: Replace with SDL_Surface
typedef struct
{
  int height;
  int width;
  int id;
  uint32_t *ptr;
  uint32_t offset;
} rsxBuffer;

int SDL_PSL1GHT_CreateWindowFramebuffer(_THIS, SDL_Window *window, Uint32 *format, void **pixels, int *pitch)
{
    rsxBuffer *surface;
    const Uint32 surface_format = SDL_PIXELFORMAT_ARGB8888;
    int w, h;

    /* Free the old framebuffer surface */
    SDL_PSL1GHT_DestroyWindowFramebuffer(_this, window);

    /* Create a new one */
    SDL_GetWindowSizeInPixels(window, &w, &h);
    *pitch = w * sizeof(Uint32);
    surface = (rsxBuffer *)SDL_calloc(1, sizeof(rsxBuffer));
    surface->ptr = rsxMemalign(64, sizeof(Uint32)*w*h);
    rsxAddressToOffset (surface->ptr, &surface->offset);

    surface->width = w;
    surface->height = h;
    surface->id = 0;

    if (!surface) {
        return -1;
    }

    /* Save the info and return! */
    SDL_SetWindowData(window, PSL1GHT_SURFACE, surface);
    *format = surface_format;
    *pixels = surface->ptr;
    return 0;
}

int SDL_PSL1GHT_UpdateWindowFramebuffer(_THIS, SDL_Window *window,
                                        const SDL_Rect *rects, int numrects)
{
    SDL_DeviceData *data = (SDL_DeviceData *)_this->driverdata;
    rsxBuffer *surface = SDL_GetWindowData(window, PSL1GHT_SURFACE);
    if (!surface)
        return SDL_SetError("Couldn't find PSL1GHT surface for window");

    /* Rotate display buffer to avoid flip-queue deadlock */
    surface->id = (surface->id + 1) % 2;

    rsxFinish(data->_CommandBuffer, 0);

    gcmSetFlip(data->_CommandBuffer, surface->id);

    /* Ensure commands are pushed to RSX */
    rsxFlushBuffer(data->_CommandBuffer);

    /* Wait for the flip to happen */
    while(gcmGetFlipStatus() != 0)
        usleep(200);

    gcmResetFlipStatus();
    rsxFinish(data->_CommandBuffer, 0);
    rsxResetCommandBuffer(data->_CommandBuffer);

    return 0;
}


void SDL_PSL1GHT_DestroyWindowFramebuffer(_THIS, SDL_Window *window)
{
    rsxBuffer *surface;

    surface = (rsxBuffer *)SDL_SetWindowData(window, PSL1GHT_SURFACE, NULL);
    if (surface->ptr != NULL)
      rsxFree (surface->ptr);
}

#endif /* SDL_VIDEO_DRIVER_PSL1GHT */

/* vi: set ts=4 sw=4 expandtab: */
