#pragma once

#include <Eigen/Eigen>
#include <iostream>
#include <iomanip>
template<typename Strm>
Strm & operator <<(Strm& out, const Eigen::Quaterniond & q)
{
    std::cout << std::setprecision(15) << q.x() << ", " << q.y() << "," << q.z() << "," << q.w();
    return out;
}


