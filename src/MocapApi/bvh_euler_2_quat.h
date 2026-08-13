#pragma once

#include "mcp_settings.h"
#include "mcp_render_settings.h"

namespace MocapApi {

    class BvhEuler2Quat
    {
    public:
        BvhEuler2Quat(const CMCPSettings &, 
            const CMCPRenderSettings &);

        bool operator()(float d0, float d1, float d2,
            float * qx, float * qy, float * qz, float * qw) const;

    private:
        EMCPUpVector _upVector;
        int _upVectorSign;
        EMCPFrontVector _frontVector;
        int _frontVectorSign;
        EMCPCoordSystem _coordSystem;
        EMCPRotatingDirection _rotatingDirection;
        EMCPBvhRotation _bvhRotationOrder;

        struct CONTEXT;

        bool run(CONTEXT & context) const;

        bool run_up_vector_z_axis(CONTEXT & context) const;
        bool run_up_vector_z_axis_front_vector_y_axis(CONTEXT & context) const;
        bool swap_yz(CONTEXT & context) const;

        bool run_up_vector_y_axis(CONTEXT & context) const;
        bool run_up_vector_y_axis_front_vector_z_axis(CONTEXT & context) const;
        bool run_up_vector_y_axis_front_vector_z_axis_right_vector_x_axis(CONTEXT & context) const;

        bool run_up_vector_y_axis_front_vector_z_axis_right_vector_n_x_axis(CONTEXT & context) const;

        bool run_last(CONTEXT & context) const;

        bool run_up_vector_z_axis_front_vector_y_axis_right_vector_x_axis(CONTEXT & context) const;

        bool run_up_vector_z_axis_front_vector_n_y_axis(CONTEXT & context) const;
        bool run_up_vector_z_axis_front_vector_x_axis(CONTEXT & context) const;

        

    };
}