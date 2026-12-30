# Stereoscopic 3D

Side-by-side stereoscopic 3D for both games, in the in-game menu's Graphics tab (PC and phone): **Stereoscopic 3D**
(Off, SbS, SbS Full) and **3D depth** (1 to 10). It needs the OpenGL renderer; the software and Compute renderers stay flat.

## What it does

The DS draws one 3D scene on the top screen. With stereo on, that scene is drawn twice, once for each eye, and the whole
picture (the 3D, the HUD, the touch screen, the menu) is laid out once for each eye. The 3D has depth; the HUD, the touch
screen and the menu sit at the screen plane. The two pictures go side by side in the window:

- **SbS** lays each eye's picture out for the whole window and squeezes it into half (for a TV or glasses that stretch each half back).
- **SbS Full** lays each eye's picture out for half the window's own shape, e.g. a 3840x1080 window is two 16:9 eyes.

## How

- `third_party/CMakeLists.txt` patches melonDS's OpenGL 3D renderer. `3DRenderVS` moves each perspective vertex sideways by
  `x * (w - plane)` in clip space (`uFfccStereo`), which is nothing at the zero-parallax plane and opposite shifts nearer and
  farther. An orthographic polygon (W 1.0, the 2D the game draws through the 3D engine) is left alone. `FfccStereoForce`
  draws a frame again although the scene did not change (the other eye's).
- The plane sits at the scene's average W, summed as the vertex buffer is built and smoothed over frames in
  `RuntimeImpl::render_eye` (a cut to a scene at another distance takes it there at once). 3D depth sets the separation:
  `depth * 0.005` of the 3D picture's width between the eyes at infinity.
- `Runtime::render_eye(eye, x)` re-draws the current render list with `GlBetween` (one per eye), as 3D at the display's
  rate does, so it also works with the 3D frame rate setting (the blended scenes are drawn for each eye).
- `GlPresenter::stereo_eye` makes `begin()` draw into an eye's own picture, and the right eye's `end()` blits both into the
  window's halves and swaps. In each game's `present()` the picture is drawn once for each eye (`draw()` with
  `game_frame` for the first only, so once-a-frame work is not done twice).

## Not done

- Anaglyph, top-and-bottom and other packings: side by side only.
- The zero-parallax plane is at the harmonic mean of the scene's W, which is nearer than the plain mean, so the nearest ground moves less sideways. The move stays a straight line in clip space: a limit on the near side opened cracks between polygons.
- Where the polygons no longer meet after the move, the 3D picture has pixels with no polygon, and the 2D layer under it (the ocean) shows as thin blue lines along seams. `GlCinema` (the 3D picture's post hook, `engine/runtime/src/gl_cinema.cpp`) fills them while an eye is drawn: an empty pixel between covered ones a few pixels apart, across or up and down, takes their colours; an empty pixel within 6% of the left or right edge takes the nearest covered one inwards. Fills over wider areas (copying from the nearer pixel or across an alike hole, up to 10% of the width) were tried and smeared the picture into a blur, and are gone.
- The blit leaves 0.2% off each side of each eye picture, the same on both, so the two eyes show the same part of the HUD (the edge columns of a texture blend with what is beyond them). A wider crop on the side the move uncovers was used to hide the ocean polygon showing through seams; with the move by each vertex's own W (below) there is none, and the crop shaved the HUD unevenly.
- The two-screen 3D (the title, cutscenes) is drawn for each eye too. The game draws it as two held pictures (the 3D lands on one screen, then the other, and the presenter keeps the one it is not on); each eye keeps its own held pictures (`GlPresenter::held_tex_[eye][screen]`, kept by `hold_wide()` in both eyes' passes), so an eye never shows a screen made for the other. A frame the renderer could not draw for each eye stays flat too. The menu is drawn into each eye's picture on one clock, and the mouse maps into the half it is over.
- The mouse and touch map to the layout of one eye (SbS Full: the left half of the window).
- The depth and the plane are not tuned by playing: depth 4 and the scene's average depth are a first guess.

- Depth of field (the cinema post pass) is off while stereoscopic 3D is on: it blurs each eye's picture on its own, which is distracting in 3D. The cinema bars are not affected.

- The cracks and wedges came from the W the vertex shift used: the DS hands on a clip W normalized for each polygon (to fit 16 bits), so neighbouring polygons moved by different amounts and opened seams that showed the ocean polygon behind. The shift now uses each vertex's own W (the W-buffer's Z, 20.12), and the plane is at the harmonic mean of those. Only W-buffer frames are moved; a Z-buffer frame stays flat.
