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
        float angle = 2.0f * M_PI * rand() / static_cast<float>(RAND_MAX);

        // Vitesse initiale entre 0 et 0.5 m/s
        float norm = 0.5f * rand() / static_cast<float>(RAND_MAX); // 0..0.5 m/s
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

// Structure POD alignée pour le GPU (doit correspondre à la struct GLSL en std430)
// Taille = (4 + 4 + 2 + 2) * 4 = 48 bytes
struct GpuParticle {
    float pos[4];   // x,y,z, padding
    float speed[4]; // x,y,z, padding
    float life[2];  // age, ageMax
    float pad[2];   // padding to make struct size a multiple of 16 bytes

    // Conversion depuis la structure CPU Particle
    static GpuParticle fromCpu(const Particle &p) {
        GpuParticle g;
        g.pos[0] = p.pos.x(); g.pos[1] = p.pos.y(); g.pos[2] = p.pos.z(); g.pos[3] = 0.0f;
        g.speed[0] = p.speed.x(); g.speed[1] = p.speed.y(); g.speed[2] = p.speed.z(); g.speed[3] = 0.0f;
        g.life[0] = p.age; g.life[1] = p.ageMax;
        g.pad[0] = g.pad[1] = 0.0f;
        return g;
    }
};

#endif // PARTICLE_H
