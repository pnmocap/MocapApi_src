#include "render_system.h"
#include "mcp_render_settings.h"
#include <functional>
#include <cassert>
#include <ostream>
#include <iostream>
#include <sstream>
#include <strstream>
#include <Eigen/Eigen>
#include "bvh_euler_2_quat.h"

namespace MocapApi {

    namespace {
        template<typename _Type>
        _Type r2d(_Type i_) {
            return static_cast<_Type>(i_ / EIGEN_PI * 180.0f );
        }
    }

    class RenderSystem::Impl 
    {
    public:
        Impl(const CMCPRenderSettings & renderSettings) 
            : _renderSettings(renderSettings)
            , _settings()
            , _bvhEuler2Quat()
            , _funTranslateV()
            , _funTranslateQ()
        {
            _settings.bvhSettings(nullptr)._bvhRotation = BvhRotation_XYZ;
        }

        bool to_q(float vx, float vy, float vz, 
            float * x_, float * y_, float * z_, float * w_)
        {
            if (nullptr == _bvhEuler2Quat) {
                _bvhEuler2Quat = std::make_unique<BvhEuler2Quat>(_settings, _renderSettings);
            }
            if ((*_bvhEuler2Quat)(vx, vy, vz,
                x_, y_, z_, w_)) {
                return true;
            }
            else {
                return false;
            }
        }
        const CMCPRenderSettings _renderSettings;
        CMCPSettings _settings;
        std::unique_ptr<BvhEuler2Quat> _bvhEuler2Quat;
        std::function<void(float*, float*, float*)> _funTranslateV;
        std::function<void(float*, float*, float*, float*)> _funTranslateQ;
    };

    namespace {
        void to_meter(float * x_, float * y_, float * z_)
        {
            *x_ = *x_ * 0.01f;
            *y_ = *y_ * 0.01f;
            *z_ = *z_ * 0.01f;
        }

        void to_cc(float * x_, float * y_, float * z_)
        {
            *x_ = -*x_;
            *y_ = -*y_;
            *z_ = -*z_;
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_ccw_yuv_pefv_rhcs(const CMCPRenderSettings & settings_) 
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem = std::make_unique<RenderSystem::Impl>(settings_);

            switch (settings_._unit)
            {
            case Unit_Centimeter:
                renderSystem->_funTranslateV = [](float * x_, float * y_, float * z_) {};
                break;
            case Uint_Meter:
                renderSystem->_funTranslateV = [](float * x_, float * y_, float * z_) {
                    to_meter(x_, y_, z_);
                };
                break;
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }
            renderSystem->_funTranslateQ = [](float * x_, float * y_, float * z_, float * w_) {};

            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_ccw_yuv_pefv(const CMCPRenderSettings & settings_)
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;

            switch (settings_._coordSystem)
            {
            case CoordSystem_RightHanded:
                renderSystem = create_render_system_ccw_yuv_pefv_rhcs(settings_);
                break;
            case CoordSystem_LeftHanded:
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }

            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_ccw_yuv(const CMCPRenderSettings & settings_)
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;
            switch (settings_._frontVector)
            {
            case FrontVector_ParityEven:
                if (settings_._frontVectorSign > 0) {
                    renderSystem = create_render_system_ccw_yuv_pefv(settings_);
                }
                else {
                    // Brian.Wang todo [02/03/2021] 
                    assert(false);
                }
                break;
            case FrontVector_ParityOdd:
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }
            return std::move(renderSystem);
        }

        void to_zuv_pefv_lhcs(float * x_, float * y_, float * z_) 
        {
            auto ty = *y_;
            *y_ = *z_;
            *z_ = ty;
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_cc_zuv_pefv_lhcs(const CMCPRenderSettings & settings_) 
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem = std::make_unique<RenderSystem::Impl>(settings_);
            switch (settings_._unit)
            {
            case Unit_Centimeter:
                renderSystem->_funTranslateV = [](float * x_, float * y_, float * z_) {
                    to_zuv_pefv_lhcs(x_, y_, z_);
                };
                break;
            case Uint_Meter:
                renderSystem->_funTranslateV = [](float * x_, float * y_, float * z_) {
                    to_zuv_pefv_lhcs(x_, y_, z_);
                    to_meter(x_, y_, z_);
                };
                break;
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }
            renderSystem->_funTranslateQ = [](float * x_, float * y_, float * z_, float * w_) {
                to_zuv_pefv_lhcs(x_, y_, z_);
                to_cc(x_, y_, z_);
            };
            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_cc_zuv_pefv(const CMCPRenderSettings & settings_) 
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;

            switch (settings_._coordSystem)
            {
            case CoordSystem_LeftHanded:
                renderSystem = create_render_system_cc_zuv_pefv_lhcs(settings_); 
                break;

            case CoordSystem_RightHanded:
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }

            return std::move(renderSystem);
        }

        void to_zuv_npefv_rhcs(float * x_, float * y_, float * z_) 
        {
            auto ty = *y_;
            *y_ = -*z_;
            *z_ = ty;
#if 0
            Eigen::Vector3f v(*x_, *y_, *z_);
            Eigen::AngleAxisf aa(-EIGEN_PI/2, Eigen::Vector3f::UnitX());
            v = aa * v;

            *x_ = v.x();
            *y_ = v.y();
            *z_ = v.z();
#endif
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_cc_zuv_npefv_rhcs(const CMCPRenderSettings & settings_)
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;
            renderSystem = std::make_unique<RenderSystem::Impl>(settings_);
            switch (settings_._unit)
            {
            case Unit_Centimeter:
                renderSystem->_funTranslateV = [](float * x_, float * y_, float * z_) {
                    to_zuv_npefv_rhcs(x_, y_, z_);
                };
                break;
            case Uint_Meter:
                renderSystem->_funTranslateV = [](float * x_, float * y_, float * z_) {
                    to_zuv_npefv_rhcs(x_, y_, z_);
                    to_meter(x_, y_, z_);
                };
                break;
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }
            renderSystem->_funTranslateQ = [](float * x_, float * y_, float * z_, float * w_) {
                to_zuv_npefv_rhcs(x_, y_, z_);
                to_cc(x_, y_, z_);
            };
            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_cc_zuv_npefv(const CMCPRenderSettings & settings_) 
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;

            switch (settings_._coordSystem)
            {
            case CoordSystem_RightHanded:
                // blender [3/3/2021 brian.wang]
                renderSystem = create_render_system_cc_zuv_npefv_rhcs(settings_);
                break;

            case CoordSystem_LeftHanded:
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }

            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_cc_zuv(const CMCPRenderSettings & settings_) 
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;
            switch (settings_._frontVector)
            {
            case FrontVector_ParityEven:
                if (settings_._frontVectorSign > 0) {
                    // ue4 [3/2/2021 brian.wang]
                    renderSystem = create_render_system_cc_zuv_pefv(settings_);
                }
                else {
                    // blender [3/2/2021 brian.wang]
                    renderSystem = create_render_system_cc_zuv_npefv(settings_);
                }
                break;
            case FrontVector_ParityOdd:
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }
            return std::move(renderSystem);
        }

        void to_yuv_pefv_lhcs(float * x_, float * y_, float * z_) 
        {
            *x_ = -*x_;
            *y_ = *y_;
            *z_ = *z_;
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_cc_yuv_pefv_lhcs(const CMCPRenderSettings & settings_) 
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem = std::make_unique<RenderSystem::Impl>(settings_);
            switch (settings_._unit)
            {
            case Unit_Centimeter:
                renderSystem->_funTranslateV = [](float * x_, float * y_, float * z_) {
                    to_yuv_pefv_lhcs(x_, y_, z_);
                };
                break;
            case Uint_Meter:
                renderSystem->_funTranslateV = [](float * x_, float * y_, float * z_) {
                    to_yuv_pefv_lhcs(x_, y_, z_);
                    to_meter(x_, y_, z_);
                };
                break;
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }
            renderSystem->_funTranslateQ = [](float * x_, float * y_, float * z_, float * w_) {
                to_yuv_pefv_lhcs(x_, y_, z_);
                to_cc(x_, y_, z_);
            };
            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_cc_yuv_pefv(const CMCPRenderSettings & settings_)
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;

            switch (settings_._coordSystem)
            {
            case CoordSystem_LeftHanded:
                // u3d [3/2/2021 brian.wang]
                renderSystem = create_render_system_cc_yuv_pefv_lhcs(settings_);
                break;
            case CoordSystem_RightHanded:
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }

            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_cc_yuv(const CMCPRenderSettings & settings_) 
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;
            switch (settings_._frontVector)
            {
            case FrontVector_ParityEven:
                if (settings_._frontVectorSign > 0) {
                    // u3d [3/2/2021 brian.wang]
                    renderSystem = create_render_system_cc_yuv_pefv(settings_);
                }
                else {
                    // Brian.Wang todo [02/03/2021] 
                    assert(false);
                }
                break;
            case FrontVector_ParityOdd:
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }
            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_ccw(const CMCPRenderSettings & settings_)
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;
            switch (settings_._upVector)
            {
            case UpVector_YAxis:
                if (settings_._upVectorSign > 0) {
                    // u3d [3/2/2021 brian.wang]
                    renderSystem = create_render_system_ccw_yuv(settings_);
                }
                else {
                    // Brian.Wang todo [02/03/2021] 
                    assert(false);
                }
                break;
            case UpVector_ZAxis:
                if (settings_._upVectorSign > 0) {
                    renderSystem = create_render_system_cc_zuv(settings_);
                }
                else {
                    // Brian.Wang todo [02/03/2021] 
                    assert(false);
                }
                break;
            case UpVector_XAxis:
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }
            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system_cc(const CMCPRenderSettings & settings_) 
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;
            switch (settings_._upVector)
            {
            case UpVector_YAxis:
                if (settings_._upVectorSign > 0) {
                    // u3d [3/2/2021 brian.wang]
                    renderSystem = create_render_system_cc_yuv(settings_);
                }
                else {
                    // Brian.Wang todo [02/03/2021] 
                    assert(false);
                }
                break;
            case UpVector_ZAxis:
                if (settings_._upVector > 0) {
                    // ue4 [3/2/2021 brian.wang]
                    renderSystem = create_render_system_cc_zuv(settings_);
                }
                else {
                    // Brian.Wang todo [02/03/2021] 
                    assert(false);
                }
                break;
            case UpVector_XAxis:
            default:
                // Brian.Wang todo [02/03/2021] 
                assert(false);
                break;
            }
            return std::move(renderSystem);
        }

        std::unique_ptr<RenderSystem::Impl> create_render_system(const CMCPRenderSettings & settings_)
        {
            std::unique_ptr<RenderSystem::Impl> renderSystem;
            switch (settings_._rotatingDirection)
            {
            case RotatingDirection_Clockwise:// u3d/ue4/blender [3/2/2021 brian.wang]
                renderSystem = create_render_system_cc(settings_);
                break;
            case RotatingDirection_CounterClockwise:// default [3/2/2021 brian.wang]
                renderSystem = create_render_system_ccw(settings_);
                break;
            default:
                assert(false);
                break;
            }
            return std::move(renderSystem);
        }
    }

    RenderSystem::RenderSystem(const CMCPRenderSettings & settings_)
        : _impl(create_render_system(settings_))
    {}

    RenderSystem::~RenderSystem() 
    {}

    bool RenderSystem::operator()(float * x_, float * y_, float * z_) 
    {
        assert(nullptr != _impl);

        if (_impl->_funTranslateV) {
            _impl->_funTranslateV(x_, y_, z_);
            return true;
        }
        else {
            return false;
        }
    }

    bool RenderSystem::operator()(float * x_, float * y_, float * z_, float * w_) 
    {
        assert(nullptr != _impl);
        Eigen::Quaterniond q(*w_, *x_, *y_, *z_);
        Eigen::Vector3d euler = q.toRotationMatrix().eulerAngles(0, 1, 2);
        if (_impl->to_q(
            static_cast<float>(r2d(euler.x())), 
            static_cast<float>(r2d(euler.y())), 
            static_cast<float>(r2d(euler.z())), 
            x_, y_, z_, w_)) {
            return true;
        }
        else {
            return false;
        }
        
        
#if 0
        if (_impl->_funTranslateQ) {
            _impl->_funTranslateQ(x_, y_, z_, w_);
            return true;
        }
        else {
            return false;
        }
#endif
    }

    RenderSystem::Impl * RenderSystem::impl(void) const 
    {
        return _impl.get();
    }
}