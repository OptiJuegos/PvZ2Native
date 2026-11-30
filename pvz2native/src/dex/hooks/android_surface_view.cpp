/* com.popcap.SexyAppFramework.AndroidSurfaceView
 *
 * The GLSurfaceView the engine renders into. Everything it asks this class is
 * about the drawing surface itself: how big it is, what GL level it has, which
 * framebuffer object represents the screen.
 */

#include <pvz2native/dex/dex.h>

#include <pvz2native/surface.h>

namespace pvz2native {
namespace dex {
namespace {

constexpr const char *kClass = "com/popcap/SexyAppFramework/AndroidSurfaceView";

/* boolean Graphics_IsOpenGLES20() -- the host context is a desktop GL
 * compatibility profile, which exposes everything GLES2 needs (and the GLES1
 * fixed-function calls the engine also makes). */
void is_opengl_es20(DexCall &d) { d.ret_bool(true); }

/* boolean Graphics_CanSetGLViewScaleFactor() */
void can_set_scale_factor(DexCall &d) { d.ret_bool(true); }

/* void Graphics_GetScreenSizeInPixels(int[] outWidthHeight)
 * void Graphics_GetScreenSizeInPoints(int[] outWidthHeight)
 *
 * The real Java fills the array from mOrigAppWidth/mOrigAppHeight. THIS is
 * where LawnApp's mOrigScreenWidth/mOrigScreenHeight ultimately come from, and
 * every geometric quantity derives from them: SetWidthHeight computes
 * mWidth = height * (origW / origH), and ReinitForSurfaceChange re-reads
 * mWidth/mHeight for landscape orientations. A bad pair collapses the viewport
 * -- the symptom was glViewport(0, 0, 0, 1280).
 *
 * The array is the first vararg, so it has to be read THROUGH the va_list:
 * writing to r3 directly scribbled over the argument block and left the real
 * array untouched. */
void get_screen_size(DexCall &d) {
    std::uint32_t out = d.arg(0);
    if (out == 0 || !d.c.in_bounds(out, 8)) return;
    d.c.write32(out + 0, pvz2_surface_width());
    d.c.write32(out + 4, pvz2_surface_height());
}

/* int Graphics_GetGLViewSysFBO() -- 0 is the default framebuffer, which is
 * exactly what the host window presents. Hooked explicitly so the answer is
 * stated rather than inherited from the unhooked default. */
void get_sys_fbo(DexCall &d) { d.ret(0); }

/* void Graphics_GetSafeRect(int[] outLeftTopRightBottom)
 *
 * The part of the screen the engine may lay UI out in, i.e. what remains after
 * the status/navigation bars and any display cutout. On a device the array is
 * filled by the Java side; left unhooked it stays whatever was on the guest
 * stack, and the engine lays the bottom-anchored widgets (the seed bank above
 * all) out against a garbage rectangle. The 9.x builds call this exactly once,
 * during LawnApp::SetWidthHeight, which is why it is easy to miss: nothing
 * fails, the seed bar is simply placed outside the visible area.
 *
 * This port owns the whole window and draws edge to edge, so the safe rect is
 * the full surface. The engine works in surface pixels here, the same space
 * Graphics_GetScreenSizeInPixels reports. */
void get_safe_rect(DexCall &d) {
    std::uint32_t out = d.arg(0);
    if (out == 0 || !d.c.in_bounds(out, 16)) return;
    /* Insets from each edge (left, top, right, bottom), not a rectangle: the
     * full-window case is all zeroes. Filling in the surface size here pushed
     * the whole UI off screen -- the main menu's Play button disappeared. */
    d.c.write32(out + 0, 0);
    d.c.write32(out + 4, 0);
    d.c.write32(out + 8, 0);
    d.c.write32(out + 12, 0);
}

}  // namespace

void register_android_surface_view(HookTable &t) {
    t.add(kClass, "Graphics_IsOpenGLES20", is_opengl_es20);
    t.add(kClass, "Graphics_CanSetGLViewScaleFactor", can_set_scale_factor);
    t.add(kClass, "Graphics_GetScreenSizeInPixels", get_screen_size);
    t.add(kClass, "Graphics_GetScreenSizeInPoints", get_screen_size);
    t.add(kClass, "Graphics_GetGLViewSysFBO", get_sys_fbo);
    t.add(kClass, "Graphics_GetSafeRect", get_safe_rect);
}

}  // namespace dex
}  // namespace pvz2native
