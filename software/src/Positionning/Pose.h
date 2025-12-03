#pragma once

#define _USE_MATH_DEFINES

#include <array>
#include <math.h>

struct Vec2D
{
    float x;
    float y;
};

struct Vec3D
{
    float x;
    float y;
    float z;
};

struct Pose3D
{
    Vec3D position;
    Vec3D orientation;
};

struct PoseAndVelocity
{
    Vec3D position;
    Vec3D orientation;
    Vec3D velocity;
};

class Matrix3D
{
public:

    static Matrix3D rotationMatrix(const Vec3D& orientation)
    {
        Matrix3D X;
        X._data[0][0] = 1;
        X._data[0][1] = 0;
        X._data[0][2] = 0;
        X._data[1][0] = 0;
        X._data[1][1] = cos(orientation.x);
        X._data[1][2] = -sin(orientation.x);
        X._data[2][0] = 0;
        X._data[2][1] = sin(orientation.x);
        X._data[2][2] = cos(orientation.x);

        Matrix3D Y;
        Y._data[0][0] = cos(orientation.y);
        Y._data[0][1] = 0;
        Y._data[0][2] = sin(orientation.y);
        Y._data[1][0] = 0;
        Y._data[1][1] = 1;
        Y._data[1][2] = 0;
        Y._data[2][0] = -sin(orientation.y);
        Y._data[2][1] = 0;
        Y._data[2][2] = cos(orientation.y);

        Matrix3D Z;
        Z._data[0][0] = cos(orientation.z);
        Z._data[0][1] = -sin(orientation.z);
        Z._data[0][2] = 0;
        Z._data[1][0] = sin(orientation.z);
        Z._data[1][1] = cos(orientation.z);
        Z._data[1][2] = 0;
        Z._data[2][0] = 0;
        Z._data[2][1] = 0;
        Z._data[2][2] = 1;

        return X.mult(Y.mult(Z));
    }

    Matrix3D mult(const Matrix3D& other)
    {
        Matrix3D res;
        for(int col = 0; col < 3; col++)
        {
            for(int row = 0; row < 3; row++)
            {
                res._data[row][col] = 0;
                for(int i = 0; i < 3; i++)
                {
                    res._data[row][col] += _data[row][i] * other._data[i][col];
                }
            }
        }
        return res;
    }

    std::array<float, 3> mult(const std::array<float, 3>& vec)
    {
        std::array<float, 3> res;
        for(int row = 0; row < 3; row++)
        {
            res[row] = 0;
            for(int col = 0; col < 3; col++)
            {
                res[row] += vec[col] * _data[row][col];
            }
        }
        return res;
    }

private:
    std::array<std::array<float, 3>, 3> _data;
};