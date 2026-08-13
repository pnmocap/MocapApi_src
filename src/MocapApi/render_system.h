#pragma once

#include <memory>

namespace MocapApi {

    class CMCPRenderSettings;

    class RenderSystem 
    {
    public:
        explicit RenderSystem(const CMCPRenderSettings & settings_);

        ~RenderSystem();

        bool operator()(float * x_, float * y_, float * z_);

        bool operator()(float * x_, float * y_, float * z_, float * w_);

        RenderSystem(const RenderSystem & other) = delete;
                
        RenderSystem& operator= (const RenderSystem & other) = delete;
                
        RenderSystem(RenderSystem && other) = delete;
                
        RenderSystem& operator= (RenderSystem && other) = delete;

        class Impl;

        Impl * impl(void) const;

    private:
        std::unique_ptr<Impl> _impl;
    };
}