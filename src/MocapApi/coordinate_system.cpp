#include "coordinate_system.h"
#include <cassert>

namespace MocapApi 
{

    struct CoordinateSystem::CONTEXT
    {
        CONTEXT(float & vx, float & vy, float &fz)
            : _x(vx)
            , _y(vy)
            , _z(fz)
            , _xN(false)
            , _yN(false)
            , _zN(false)
        {}

        float & _x;
        float & _y;
        float & _z;

        bool _xN;
        bool _yN;
        bool _zN;

    };

    CoordinateSystem::CoordinateSystem(const CMCPRenderSettings & renderSettings)
        : _upVector(renderSettings._upVector)
        , _upVectorSign(renderSettings._upVectorSign)
        , _frontVector(renderSettings._frontVector)
        , _frontVectorSign(renderSettings._frontVectorSign)
        , _coordSystem(renderSettings._coordSystem)
        , _uint(renderSettings._unit)
        , _rotatingDirection(renderSettings._rotatingDirection)
    {}

    CoordinateSystem::~CoordinateSystem() 
    {}

    bool CoordinateSystem::operator()(float& qx, float& qy, float& qz, float& qw) 
    {
        CONTEXT context(qx, qy, qz);
        bool r = run_v3(context);
        if (r) {
            switch (_rotatingDirection)
            {
            case RotatingDirection_Clockwise:
                qw = -qw;
                break;
            case RotatingDirection_CounterClockwise:
                break;
            default:
                // error [6/15/2022 brian.wang]
                assert(false);
                r = false;
                break;
            }
        }
        return r;
    }

    bool CoordinateSystem::operator()(float & vx, float & vy, float &vz) 
    {
        CONTEXT context(vx, vy, vz);
        bool r = run_v3(context);
        if (r) {
            switch (_uint)
            {
            case MocapApi::Unit_Centimeter:
                // default/ue4 [1/15/2021 brian.wang]
                break;
            case MocapApi::Uint_Meter:
                // blender/u3d [1/15/2021 brian.wang]
                vx *= 0.01f;
                vy *= 0.01f;
                vz *= 0.01f;
                break;
            default:
                assert(false);
                break;
            }
        }
        return r;
    }

    bool CoordinateSystem::run_v3(CONTEXT & context) 
    {
        bool r = false;
        switch (_upVector)
        {
        case UpVector_XAxis:
            break;
        case UpVector_YAxis:
            if (_upVectorSign > 0) {
                // u3d [1/15/2021 brian.wang]
                r = run_up_vector_y_axis(context);
            }
            else {
                // Brian.Wang todo [17/11/2020] 
                assert(false);
            }
            break;
        case UpVector_ZAxis:
            if (_upVectorSign > 0) {
                // blender/ue4 [1/15/2021 brian.wang]
                r = run_up_vector_z_axis(context);
            }
            else {
                // Brian.Wang todo [17/11/2020] 
                assert(false);
            }
            break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }

    bool CoordinateSystem::run_up_vector_z_axis(CONTEXT & context) 
    {
        bool r = false;
        switch (_frontVector)
        {
        case FrontVector_ParityEven:
            if (_frontVectorSign > 0) {
                // ue4 [1/15/2021 brian.wang]
                r = run_up_vector_z_axis_front_vector_y_axis(context);
            }
            else {
                // blender [1/15/2021 brian.wang]
                r = run_up_vector_z_axis_front_vector_n_y_axis(context);
            }
            break;
        case FrontVector_ParityOdd:
          if (_frontVectorSign > 0) {
            // ue4 [1/15/2021 brian.wang]
            r = run_up_vector_z_axis_front_vector_x_axis(context);
          } else {
            // blender [1/15/2021 brian.wang]
            r = run_up_vector_z_axis_front_vector_n_x_axis(context);
          }
            break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }

    bool CoordinateSystem::run_up_vector_y_axis(CONTEXT & context) 
    {
        bool r = false;
        switch (_frontVector)
        {
        case MocapApi::FrontVector_ParityEven:
            if (_frontVectorSign > 0) {
                // u3d [1/15/2021 brian.wang]
                r = run_up_vector_y_axis_front_vector_z_axis(context);
            }
            else {
                r = run_up_vector_y_axis_front_vector_n_z_axis(context);
            }
            break;
        case MocapApi::FrontVector_ParityOdd:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }

    bool CoordinateSystem::run_up_vector_y_axis_front_vector_n_z_axis(CONTEXT & context) 
    {
        bool r = false;
        switch (_coordSystem)
        {
        case CoordSystem_LeftHanded:
        {
            auto t = context._y;
            context._y = context._z;
            context._z = t;
            r = true;
        }   break;
        case CoordSystem_RightHanded:
        {
            auto t = context._y;
            context._y = -context._z;
            context._z = t;
            r = true;
        } break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }

    bool CoordinateSystem::run_up_vector_z_axis_front_vector_n_y_axis(CONTEXT & context) 
    {
        bool r = false;
        switch (_coordSystem)
        {
        case CoordSystem_LeftHanded:
        {
            // Brian.Wang todo [15/01/2021] 
            assert(false);
        }   break;
        case CoordSystem_RightHanded:
        {
            // blender [1/15/2021 brian.wang]
            auto t = context._y;
            context._y = -context._z;
            context._z = t;
            r = true;
        } break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }
    bool CoordinateSystem::run_up_vector_z_axis_front_vector_n_x_axis(
        CONTEXT& context) {
      // Brian.Wang todo [24/10/2024] 
      assert(false);
      return false;
    }

    bool CoordinateSystem::run_up_vector_z_axis_front_vector_x_axis(
        CONTEXT& context) {
      bool r = false;
      switch (_coordSystem)
      {
        case CoordSystem_LeftHanded: {
        // 未测试 [10/24/2024 Brian.Wang]
          auto t = context._x;
          context._x = context._y;
          context._y = context._z;
          context._z = t;
          r = true;
        }
          break;
      case CoordSystem_RightHanded: {
        // 智元 [10/24/2024 Brian.Wang]
        auto t = context._z;
        context._z = context._y;
        context._y = context._x;
        context._x = t;
        r = true;
      } break;
      default:
        // Brian.Wang todo [24/10/2024]
        assert(false);
        break;
      }
      return r;
    }

    bool CoordinateSystem::run_up_vector_z_axis_front_vector_y_axis(CONTEXT & context) 
    {
        bool r = false;
        switch (_coordSystem)
        {
        case CoordSystem_LeftHanded:
        {
            // ue4 [1/15/2021 brian.wang]
            auto t = context._y;
            context._y = context._z;
            context._z = t;
            r = true;
        }   break;
        case CoordSystem_RightHanded:
        {
            auto t = context._y;
            context._y = context._z;
            context._z = t;
            context._x = -context._x;
            r = true;
        } break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }

    bool CoordinateSystem::run_up_vector_y_axis_front_vector_z_axis(CONTEXT & context) 
    {
        bool r = false;
        switch (_coordSystem)
        {
        case CoordSystem_LeftHanded:
            // u3d [1/15/2021 brian.wang]
            context._x = -context._x;
            r = true;
        	break;
        case CoordSystem_RightHanded: // default [1/15/2021 brian.wang]
            r = true;
            break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }
}