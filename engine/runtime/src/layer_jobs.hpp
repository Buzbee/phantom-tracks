// Layer jobs (ntr::LayerJob): the requests handed to melonDS's 2D compositor (our GPU2D_OpenGL.cpp patch, see
// third_party/CMakeLists.txt) and the pictures it made, put on the Frame; for jobs that ask for their pixels, a copy at
// 1x read back through a pixel buffer a frame later (a wait, if the GPU is not done with it by then), or once the GPU
// is done with it (LayerJob::lazy: no wait).
#pragma once

#include <cstdint>
#include <vector>

#include "ntr/runtime.hpp"

namespace ntr {

class LayerJobs {
public:
    LayerJobs() = default;
    LayerJobs(const LayerJobs&) = delete;
    LayerJobs& operator=(const LayerJobs&) = delete;

    // The jobs for the next frames (from Host::on_frame, between frames). `gl`: a GL renderer is in use.
    void set(const LayerJob* jobs, int count, bool gl);
    // The frame is drawn: its pictures onto `frame` (GL renderers), the reads started and finished, ready for the
    // next frame. `scale`: the renderer's.
    void finish_frame(Frame& frame, bool gl, int scale);
    // A new renderer: everything made for the old one deleted (`names_valid`) or forgotten (the context is gone).
    void reset(bool names_valid);

private:
    struct Read {
        LayerJob job;
        unsigned fbo_src = 0, fbo_dst = 0, tex = 0, pbo = 0;
        void* fence = nullptr;  // (a GLsync) signalled once the read is in the pixel buffer; null: not known
        int w = 0;          // DS pixels across
        int wide_layer = -1, pixels_wide_layer = -1;  // Frame::wide_layer of the pending read's frame, of `pixels`'
        bool pending = false;  // a read is in the pixel buffer
        bool have = false;     // `pixels` holds a picture of `job`
        std::vector<uint32_t> pixels;
    };
    void apply();
    void start_read(Read& r, unsigned tex, int w, int h, int scale);
    void finish_read(Read& r);
    static bool ready(const Read& r);
    static void drop_fence(Read& r);
    void drop(Read& r, bool names_valid);

    std::vector<LayerJob> jobs_;
    Read read_[kMaxLayerJobs];
    bool gl_ = false;
};

}  // namespace ntr
