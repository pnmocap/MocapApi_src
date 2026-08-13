#pragma once
#include "mcp_render_settings.h"
namespace MocapApi 
{
    class CoordinateSystem 
    {
    public:
        explicit CoordinateSystem(const CMCPRenderSettings &);

        ~CoordinateSystem();

        bool operator()(float & vx, float & vy, float &vz);

        bool operator()(float& qx, float& qy, float& qz, float & qw);

    private:
        struct CONTEXT;
        EMCPUpVector _upVector;
        int _upVectorSign;
        EMCPFrontVector _frontVector;
        int _frontVectorSign;
        EMCPCoordSystem _coordSystem;
        EMCPUnit _uint;
        EMCPRotatingDirection _rotatingDirection;

        bool run_v3(CONTEXT & context);

        bool run_up_vector_z_axis(CONTEXT & context);

        bool run_up_vector_z_axis_front_vector_y_axis(CONTEXT & context);

        bool run_up_vector_z_axis_front_vector_x_axis(CONTEXT & context);

        bool run_up_vector_y_axis(CONTEXT & context);

        bool run_up_vector_y_axis_front_vector_z_axis(CONTEXT & context);

        bool run_up_vector_y_axis_front_vector_n_z_axis(CONTEXT & context);

        bool run_up_vector_z_axis_front_vector_n_y_axis(CONTEXT & context);

        bool run_up_vector_z_axis_front_vector_n_x_axis(CONTEXT & context);
    };
}