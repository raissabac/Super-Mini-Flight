#pragma once

#include <cmath>

//vai servir para eliminar todos os X/Y/Z soltos da fase2 e encapsular o produto escalar

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    Vec3() = default;
    Vec3(double x, double y, double z) : x(x), y(y), z(z) {}

    Vec3 operator+(const Vec3& outro) const {
        return {x + outro.x, y + outro.y, z + outro.z};
    }

    Vec3 operator-(const Vec3& outro) const {
        return {x - outro.x, y - outro.y, z - outro.z};
    }

    Vec3 operator-() const {
        return {-x, -y, -z};
    }

    Vec3 operator*(double escalar) const {
        return {x * escalar, y * escalar, z * escalar};
    }

    Vec3 operator/(double escalar) const {
        return {x / escalar, y / escalar, z / escalar};
    }

    double comprimento() const {
        return std::sqrt(x * x + y * y + z * z);
    }

    Vec3 normalizado() const {
        const double comp = comprimento();
        if (comp > 0.000001) {
            return {x / comp, y / comp, z / comp};
        }
        return *this;
    }

    double produtoEscalar(const Vec3& outro) const {
        return x * outro.x + y * outro.y + z * outro.z;
    }

    Vec3 produtoVetorial(const Vec3& outro) const {
        return {
            y * outro.z - z * outro.y,
            z * outro.x - x * outro.z,
            x * outro.y - y * outro.x
        };
    }

    // Formula de rotacao de Rodrigues em torno de um eixo unitario
    Vec3 rotacionarEmTorno(const Vec3& eixo, double angulo) const {
        const double c = std::cos(angulo);
        const double s = std::sin(angulo);
        const Vec3 cruz = eixo.produtoVetorial(*this);
        const double escalar = eixo.produtoEscalar(*this);

        const Vec3 rotacionado = (*this) * c + cruz * s + eixo * (escalar * (1.0 - c));
        return rotacionado.normalizado();
    }
};