#include "bvh_euler_2_quat.h"
#include <iostream>
#include <ostream>
#include <strstream>
#include <sstream>
#include <Eigen/Eigen>
#include "eigen_debug.hpp"

//  #define DEBUG_TO_Q

#define NEGATE(d0, d1, d2)  \
    if (context._neg##d0) {  \
        context.v[0] = -context.v[0];\
    }\
    if (context._neg##d1) {\
        context.v[1] = -context.v[1];\
    }\
    if (context._neg##d2) {\
        context.v[2] = -context.v[2]; \
    }

#define SWAP_ITEM(s0,s1,s2,d0,d1,d2)\
    case BvhRotation_##s0##s1##s2:\
        NEGATE(s0, s1, s2);\
        context.bvhRotationOrder = BvhRotation_##d0##d1##d2;\
        break

#define BEGIN_WAP_FUNCTION(class_name, method_name)\
    bool class_name::method_name(CONTEXT & context) const \
    {\
        bool r = false;\
        switch (_bvhRotationOrder)\
        {

#define END_WAP_FUNCTION()\
        default:\
            assert(false);\
            break;\
        }\
        r = run_last(context);\
        return r;\
    }

namespace MocapApi {

    namespace {
        template<typename _Type>
        _Type d2r(_Type i_) {
            return static_cast<_Type>(i_ / 180.0f * EIGEN_PI);
        }

        template<typename CONTEXT>
        void negate(CONTEXT & context){
#define CASE_NEGATE(a0,a1,a2)   \
case BvhRotation_##a0##a1##a2:\
    NEGATE(a0,a1,a2);\
    break
            switch (context.bvhRotationOrder)
            {
                CASE_NEGATE(X, Y, Z);
                CASE_NEGATE(X, Z, Y);
                CASE_NEGATE(Y, X, Z);
                CASE_NEGATE(Y, Z, X);
                CASE_NEGATE(Z, X, Y);
                CASE_NEGATE(Z, Y, X);
            default:
                // Brian.Wang todo [17/11/2020] 
                assert(false);
                break;
            }
#undef CASE_NEGATE
        }
    }

    struct BvhEuler2Quat::CONTEXT 
    {
        float v[3];
        float * qx;
        float * qy;
        float * qz;
        float * qw;

        EMCPBvhRotation bvhRotationOrder;
        bool _negX;
        bool _negY;
        bool _negZ;
        
    };

    BvhEuler2Quat::BvhEuler2Quat(const CMCPSettings &settings,
        const CMCPRenderSettings & renderSettings) 
        : _upVector(renderSettings._upVector)
        , _upVectorSign(renderSettings._upVectorSign)
        , _frontVector(renderSettings._frontVector)
        , _frontVectorSign(renderSettings._frontVectorSign)
        , _coordSystem(renderSettings._coordSystem)
        , _rotatingDirection(renderSettings._rotatingDirection)
        , _bvhRotationOrder(settings.bvhSettings()._bvhRotation)
    {
    }

    bool BvhEuler2Quat::operator()(float d0, float d1, float d2,
        float * qx, float * qy, float * qz, float * qw) const 
    {
        bool r = false;
        CONTEXT context = { d0, d1, d2,
            qx, qy, qz, qw ,
            _bvhRotationOrder, 
            false, false , false 
        };
        context.bvhRotationOrder = _bvhRotationOrder;
        switch (_rotatingDirection)
        {
        case RotatingDirection_Clockwise:// ue4/u3d/blender [1/15/2021 brian.wang]
        {
            context.v[0] = -context.v[0];
            context.v[1] = -context.v[1];
            context.v[2] = -context.v[2];
            r = run(context);
        }   break;
        case RotatingDirection_CounterClockwise:// defulat [1/15/2021 brian.wang]
            r = run(context);
            break;
        default:
            // log error [11/13/2020 brian.wang]
            assert(false);
            break;
        }
        return r;
    }

    bool BvhEuler2Quat::run(CONTEXT & context) const 
    {
        bool r = false;
        switch (_upVector)
        {
        case UpVector_XAxis:
            break;
        case UpVector_YAxis:
            if (_upVectorSign > 0) {
                // u3d/default [1/15/2021 brian.wang]
                r = run_up_vector_y_axis(context);
            }
            else {
                //r = run_up_vector__z_axis(context);
            }
            break;
        case UpVector_ZAxis:
            if (_upVectorSign > 0) {
                // ue4/blender [1/15/2021 brian.wang]
                r = run_up_vector_z_axis(context);
            }
            else {
                //r = run_up_vector__z_axis(context);
            }
            break;
        }
        return r;
    }

    bool BvhEuler2Quat::run_up_vector_y_axis(CONTEXT & context) const
    {
        bool r = false;
        switch (_frontVector)
        {
        case FrontVector_ParityEven:
            if (_frontVectorSign > 0) {
                // u3d/default [1/15/2021 brian.wang]
                r = run_up_vector_y_axis_front_vector_z_axis(context);
            }
            else {
                // Brian.Wang todo [16/11/2020] 
                assert(false);
            }
            break;
        case FrontVector_ParityOdd:
            // Brian.Wang todo [16/11/2020] 
            assert(false);
            break;
        default:
            // Brian.Wang todo [16/11/2020] 
            assert(false);
            break;
        }
        return r;
    }

    bool BvhEuler2Quat::run_up_vector_y_axis_front_vector_z_axis(CONTEXT & context) const 
    {
        bool r = false;
        switch (_coordSystem)
        {
        case CoordSystem_LeftHanded:
            // u3d [1/15/2021 brian.wang]
            r = run_up_vector_y_axis_front_vector_z_axis_right_vector_x_axis(context);
            break;
        case CoordSystem_RightHanded:
            // default [3/2/2021 brian.wang]
            r = run_up_vector_y_axis_front_vector_z_axis_right_vector_n_x_axis(context);
            break;
        default:
            // Brian.Wang todo [16/11/2020] 
            assert(false);
            break;
        }
        return r;
    }

    bool BvhEuler2Quat::run_up_vector_y_axis_front_vector_z_axis_right_vector_n_x_axis(CONTEXT & context) const 
    {
        // default [1/15/2021 brian.wang]
        return run_last(context);
    }

    bool BvhEuler2Quat::run_up_vector_y_axis_front_vector_z_axis_right_vector_x_axis(CONTEXT & context) const 
    {
        context._negX = true;
        negate(context);
        return run_last(context);
    }

    bool BvhEuler2Quat::run_up_vector_z_axis(CONTEXT & context) const 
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
            // for 智元 [11/5/2024 Brian.Wang]
            r = run_up_vector_z_axis_front_vector_x_axis(context);
          }
          break;
            break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }

    bool BvhEuler2Quat::run_up_vector_z_axis_front_vector_n_y_axis(CONTEXT & context) const 
    {
        bool r = false;
        switch (_coordSystem)
        {
        case MocapApi::CoordSystem_RightHanded:
            // blender [1/15/2021 brian.wang]
            context._negZ = true;
            r = swap_yz(context);
            break;
        case MocapApi::CoordSystem_LeftHanded:
            r = swap_yz(context);
            break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }
    bool
    BvhEuler2Quat::run_up_vector_z_axis_front_vector_x_axis(
        CONTEXT &context) const {
      bool r = false;
      switch (_coordSystem) {
        case MocapApi::CoordSystem_RightHanded:
          // for 智元 [11/5/2024 Brian.Wang
         switch (_bvhRotationOrder)
         {
         case BvhRotation_YXZ:
             context.bvhRotationOrder = BvhRotation_ZYX;
             r = true;
         	break;
         }
          break;
        default:
          // Brian.Wang todo [17/11/2020]
          assert(false);
          break;
      }
      if (r) {
        r = run_last(context);
      }
      return r;
    }
    bool BvhEuler2Quat::run_up_vector_z_axis_front_vector_y_axis(CONTEXT & context) const 
    {
        bool r = false;
        switch (_coordSystem)
        {
        case MocapApi::CoordSystem_RightHanded:
            context._negX = true;
            r = swap_yz(context);
            break;
        case MocapApi::CoordSystem_LeftHanded:// ue4 [1/15/2021 brian.wang]
            r = swap_yz(context);
            break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        return r;
    }

    BEGIN_WAP_FUNCTION(BvhEuler2Quat, swap_yz)
        SWAP_ITEM(X, Y, Z, X, Z, Y);
        SWAP_ITEM(X, Z, Y, X, Y, Z);
        SWAP_ITEM(Y, X, Z, Z, X, Y);
        SWAP_ITEM(Y, Z, X, Z, Y, X);
        SWAP_ITEM(Z, X, Y, Y, X, Z);
        SWAP_ITEM(Z, Y, X, Y, Z, X);
    END_WAP_FUNCTION()

    bool BvhEuler2Quat::run_last(CONTEXT & context) const 
    {
        std::unique_ptr<Eigen::Quaterniond> q;
        switch (context.bvhRotationOrder)
        {
        case BvhRotation_XYZ:
#ifdef DEBUG_TO_Q
            std::cout << "BvhRotation_XYZ" << std::endl;
            std::cout << std::setprecision(15) 
                << context.v[0] << ", " << context.v[1] << ", " << context.v[2] 
                << std::endl;
#endif
            q = std::make_unique<Eigen::Quaterniond>(
                Eigen::AngleAxisd(d2r(context.v[0]), Eigen::Vector3d::UnitX())*
                Eigen::AngleAxisd(d2r(context.v[1]), Eigen::Vector3d::UnitY())*
                Eigen::AngleAxisd(d2r(context.v[2]), Eigen::Vector3d::UnitZ())
                );
            break;
        case BvhRotation_XZY:
#ifdef DEBUG_TO_Q
            std::cout << "BvhRotation_XZY" << std::endl;
            std::cout << std::setprecision(15) 
                << context.v[0] << ", " << context.v[1] << ", " << context.v[2] 
                << std::endl;
#endif
            q = std::make_unique<Eigen::Quaterniond>(
                Eigen::AngleAxisd(d2r(context.v[0]), Eigen::Vector3d::UnitX())*
                Eigen::AngleAxisd(d2r(context.v[1]), Eigen::Vector3d::UnitZ())*
                Eigen::AngleAxisd(d2r(context.v[2]), Eigen::Vector3d::UnitY())
                );
            break;
        case BvhRotation_YXZ:
#ifdef DEBUG_TO_Q
            std::cout << "BvhRotation_YXZ" << std::endl;
            std::cout << std::setprecision(15)
                << context.v[0] << ", " << context.v[1] << ", " << context.v[2]
                << std::endl;
#endif
            q = std::make_unique<Eigen::Quaterniond>(
                Eigen::AngleAxisd(d2r(context.v[0]), Eigen::Vector3d::UnitY())*
                Eigen::AngleAxisd(d2r(context.v[1]), Eigen::Vector3d::UnitX())*
                Eigen::AngleAxisd(d2r(context.v[2]), Eigen::Vector3d::UnitZ())
                );
            break;
        case BvhRotation_YZX:
#ifdef DEBUG_TO_Q
            std::cout << "BvhRotation_YZX" << std::endl;
            std::cout << std::setprecision(15)
                << context.v[0] << ", " << context.v[1] << ", " << context.v[2]
                << std::endl;
#endif
            q = std::make_unique<Eigen::Quaterniond>(
                Eigen::AngleAxisd(d2r(context.v[0]), Eigen::Vector3d::UnitY())*
                Eigen::AngleAxisd(d2r(context.v[1]), Eigen::Vector3d::UnitZ())*
                Eigen::AngleAxisd(d2r(context.v[2]), Eigen::Vector3d::UnitX())
                );
            break;
        case BvhRotation_ZXY:
#ifdef DEBUG_TO_Q
            std::cout << "BvhRotation_ZXY" << std::endl;
            std::cout << std::setprecision(15)
                << context.v[0] << ", " << context.v[1] << ", " << context.v[2]
                << std::endl;
            {
                //  [3/3/2021 brian.wang]
                Eigen::Quaterniond qz(Eigen::AngleAxisd(d2r(context.v[0]), Eigen::Vector3d::UnitZ())),
                    qx(Eigen::AngleAxisd(d2r(context.v[1]), Eigen::Vector3d::UnitX())),
                    qy(Eigen::AngleAxisd(d2r(context.v[2]), Eigen::Vector3d::UnitY()));
                std::cout << qx << std::endl;
                std::cout << qy << std::endl;
                std::cout << qz << std::endl;

                Eigen::Quaterniond qt0 = qz * qx;
                std::cout << qt0 << std::endl;
                Eigen::Quaterniond qt1 = qt0*qy;
                std::cout << qt1 << std::endl;
            }
#endif
            q = std::make_unique<Eigen::Quaterniond>(
                Eigen::AngleAxisd(d2r(context.v[0]), Eigen::Vector3d::UnitZ())*
                Eigen::AngleAxisd(d2r(context.v[1]), Eigen::Vector3d::UnitX())*
                Eigen::AngleAxisd(d2r(context.v[2]), Eigen::Vector3d::UnitY())
                );
            break;
        case BvhRotation_ZYX:
#ifdef DEBUG_TO_Q
            std::cout << "BvhRotation_ZYX" << std::endl;
            std::cout << std::setprecision(15)
                << context.v[0] << ", " << context.v[1] << ", " << context.v[2]
                << std::endl;
#endif
            q = std::make_unique<Eigen::Quaterniond>(
                Eigen::AngleAxisd(d2r(context.v[0]), Eigen::Vector3d::UnitZ())*
                Eigen::AngleAxisd(d2r(context.v[1]), Eigen::Vector3d::UnitY())*
                Eigen::AngleAxisd(d2r(context.v[2]), Eigen::Vector3d::UnitX())
                );
            break;
        default:
            // Brian.Wang todo [17/11/2020] 
            assert(false);
            break;
        }
        if (q) {
            *context.qx = static_cast<float>(q->x());
            *context.qy = static_cast<float>(q->y());
            *context.qz = static_cast<float>(q->z());
            *context.qw = static_cast<float>(q->w());
            return true;
        }
        else {
            return false;
        }
    }
}