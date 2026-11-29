#include "Camera.hpp"

#include <GL/gl.h>
#include <GL/glu.h>
#include <algorithm>

Camera::Camera(double fov, double inclinacao, double fatorAlturaOlho)
    : fovBase(fov),
      fovAtual(fov),
      inclinacao(inclinacao),
      fatorAlturaOlho(fatorAlturaOlho) {}

void Camera::atualizarFov(double fracaoVelocidade, double dt) {
    const double fracaoLimitada = std::clamp(fracaoVelocidade, 0.0, 1.0);
    const double intervaloAceleracao = 1.0 - FRACAO_CRUZEIRO_INICIAL;
    const double progressoAceleracao = std::clamp(
        (fracaoLimitada - FRACAO_CRUZEIRO_INICIAL) / intervaloAceleracao,
        0.0,
        1.0);
    const double fovAlvo = fovBase + FOV_EXTRA * progressoAceleracao;
    const double peso = std::clamp(FATOR_SUAVIZACAO_FOV * dt, 0.0, 1.0);
    fovAtual += (fovAlvo - fovAtual) * peso;
}

void Camera::configurarProjecao(int largura, int altura, double raioPlaneta, double raioCena) const {
    if (largura <= 0 || altura <= 0) return;

    glViewport(0, 0, largura, altura);

    const double aspecto = static_cast<double>(largura) / altura;
    const double nearPlane = std::max(0.001, 0.01 * raioPlaneta);
    const double farPlane = 20.0 * raioCena;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(fovAtual, aspecto, nearPlane, farPlane);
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
