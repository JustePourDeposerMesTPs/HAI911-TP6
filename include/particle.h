#ifndef PARTICLE_H
#define PARTICLE_H
#include <QVector3D>
#include <cmath>

struct Particle {
    QVector3D pos;
    QVector3D speed;
    float age = 0;
    float ageMax = 2.0f; // seconds


    void init() {
        pos = QVector3D(0.0, 0.0, 0.0);
        float angle = 2.0f * M_PI * rand() / RAND_MAX;

        // Vitesse initiale entre 0 et 0.5 m/s
        float norm = 0.5f * rand() / RAND_MAX; // 0..0.5 m/s
        speed = QVector3D(norm * cos(angle), norm * sin(angle), 5.0f * rand() / static_cast<float>(RAND_MAX));
        age = 0.0f;
        ageMax = 1.0f + 2.0f * rand() / static_cast<float>(RAND_MAX); // lifetime in seconds
    }

    // Animation basée sur le temps écoulé dt (en secondes)
    void animate(float dt) {
        const float GRAVITY = 9.81f; // m/s^2
        // on applique la gravité à la vitesse
        speed.setZ(speed.z() - GRAVITY * dt);
        // on met à jour la position en fonction de la vitesse
        pos += speed * dt;

        // collision avec le sol (plan z=0)
        if (pos.z() < 0.0f) {
            pos.setZ(0.0f);
            speed.setZ(-0.6f * speed.z()); // restitution
            // damp horizontal speed a bit on bounce
            speed.setX(0.98f * speed.x());
            speed.setY(0.98f * speed.y());
        }
        age += dt;
        if (age >= ageMax) init();
    }
};

#endif // PARTICLE_H
