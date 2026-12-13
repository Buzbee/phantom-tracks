// Layer jobs (ntr::LayerJob): the requests handed to melonDS's 2D compositor (our GPU2D_OpenGL.cpp patch, see
// third_party/CMakeLists.txt) and the pictures it made, put on the Frame; for jobs that ask for their pixels, a copy at
// 1x read back through a pixel buffer a frame later (no wait on the GPU).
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
        int w = 0;          // DS pixels across
        bool pending = false;  // a read is in the pixel buffer
        bool have = false;     // `pixels` holds a picture of `job`
        std::vector<uint32_t> pixels;
    };
    void apply();
    void start_read(Read& r, unsigned tex, int w, int h, int scale);
    void finish_read(Read& r);
    void drop(Read& r, bool names_valid);

    std::vector<LayerJob> jobs_;
    Read read_[kMaxLayerJobs];
    bool gl_ = false;
};

}  // namespace ntr
