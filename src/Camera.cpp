#include "Camera.hpp"

#include <GL/gl.h>
#include <GL/glu.h>
#include <algorithm>

Camera::Camera(double fov, double inclinacao, double fatorAlturaOlho)
    : fov(fov),
      inclinacao(inclinacao),
      fatorAlturaOlho(fatorAlturaOlho) {}

void Camera::configurarProjecao(int largura, int altura, double raioPlaneta, double raioCena) const {
    if (largura <= 0 || altura <= 0) return;

    glViewport(0, 0, largura, altura);

    const double aspecto = static_cast<double>(largura) / altura;
    const double nearPlane = std::max(0.001, 0.01 * raioPlaneta);
    const double farPlane = 20.0 * raioCena;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fov, aspecto, nearPlane, farPlane);
    glMatrixMode(GL_MODELVIEW);
}

void Camera::aplicarVisaoPiloto(const Aviao& aviao, double raioPlaneta) const {
    const double alturaOlho = fatorAlturaOlho * raioPlaneta;
    const Vec3 camera = aviao.getPosicao() + aviao.getUp() * alturaOlho;
    const Vec3 visao = (aviao.getFront() - aviao.getUp() * inclinacao).normalizado();
    const Vec3 alvo = camera + visao;
    const Vec3& up = aviao.getUp();

    gluLookAt(camera.x, camera.y, camera.z,
              alvo.x, alvo.y, alvo.z,
              up.x, up.y, up.z);
}