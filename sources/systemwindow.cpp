#include "systemwindow.h"
#include <QMatrix4x4>
#include <QOpenGLShader>
#include <QScreen>
#include <QtMath>
#include <QDebug>
#include <QMouseEvent>
#include <QOpenGLFunctions>
#include <QOpenGLFunctions_4_3_Core>
#include <QDateTime>
#include <QImage>
#include <cstring>

void ParticleSystemWindow::initialize() {
    m_context = new QOpenGLContext(this);
    m_context->create();

    //Switch to OpenGL context
    m_context->makeCurrent(this);
    gl43 = QOpenGLContext::currentContext()->versionFunctions<QOpenGLFunctions_4_3_Core>();
    if (!gl43) {
        qFatal("Impossible to initialize OpenGLFunction 4.3 Core.");
    }
    gl43->initializeOpenGLFunctions();
    srand(static_cast<unsigned int>(QDateTime::currentMSecsSinceEpoch() & 0xFFFFFFFF));

    particles.resize(numParticles);
    for (auto& p : particles) p.init();

    vbo.create();

    m_camera.setAspectRatio(width() / float(height()));

    program = new QOpenGLShaderProgram(this);
    program->addShaderFromSourceFile(QOpenGLShader::Vertex, "./shaders/particle.vert");
    program->addShaderFromSourceFile(QOpenGLShader::Geometry, "./shaders/particle.geom");
    program->addShaderFromSourceFile(QOpenGLShader::Fragment, "./shaders/particle.frag");
    program->link();
    program->bind();

    matrixUniform = program->uniformLocation("mvp");

    // Load texture from data/smoke.png
    QImage img("./data/smoke.png");
    if (!img.isNull()) {
        // Ensure correct orientation for OpenGL
        img = img.convertToFormat(QImage::Format_RGBA8888).mirrored();
        texture = new QOpenGLTexture(img);
        texture->setMinificationFilter(QOpenGLTexture::LinearMipMapLinear);
        texture->setMagnificationFilter(QOpenGLTexture::Linear);
        texture->setWrapMode(QOpenGLTexture::ClampToEdge);

        // Bind sampler uniform to texture unit 0
        GLint texLoc = program->uniformLocation("tex");
        if (texLoc >= 0) {
            program->setUniformValue(texLoc, 0);
        }
    } else {
        qWarning() << "Failed to load texture ./data/smoke.png";
    }

    glEnable(GL_PROGRAM_POINT_SIZE);
    glPointSize(5.0f);

    // on démarre le timer pour le delta-time
    m_timer.start();

    // --- Ajout du compute shader ---
    computeProgram = new QOpenGLShaderProgram(this);
    bool ok = computeProgram->addShaderFromSourceFile(QOpenGLShader::Compute, "./shaders/particle.comp");
    if (!ok) {
        qFatal("Failed to compile compute shader: %s", qPrintable(computeProgram->log()));
    }
    if (!computeProgram->link()) {
        qFatal("Failed to link compute program: %s", qPrintable(computeProgram->log()));
    }

    // --- On crée le SSBO et on initialise avec les données des particules ---
    std::vector<GpuParticle> gpuData;
    gpuData.reserve(numParticles);
    for (const auto &p : particles) gpuData.push_back(GpuParticle::fromCpu(p));

    gl43->glGenBuffers(1, &ssbo);
    gl43->glBindBuffer(GL_SHADER_STORAGE_BUFFER, ssbo);
    gl43->glBufferData(GL_SHADER_STORAGE_BUFFER, gpuData.size() * sizeof(GpuParticle), gpuData.data(), GL_DYNAMIC_COPY);
    // On bind le SSBO à l'index 0 (doit correspondre à layout(binding = 0) dans le shader)
    gl43->glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo);
    // Unbind
    gl43->glBindBuffer(GL_SHADER_STORAGE_BUFFER, 0);

    // On libère le programme
    computeProgram->release();
}

void ParticleSystemWindow::render() {
    const qreal retinaScale = devicePixelRatio();
    glViewport(0, 0, width() * retinaScale, height() * retinaScale);
    glEnable(GL_DEPTH_TEST);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(1.f, 1.0f, 1.0f, 1.0f);

    // on calcule le delta-time
    qint64 ms = m_timer.restart();
    float dt = ms / 1000.0f; // seconds
    // on limite le dt pour éviter les gros sauts (ex : si on change de fenêtre)
    if (dt > 0.05f) dt = 0.05f;

    // --- On lance le compute shader pour mettre à jour les particules ---
    computeProgram->bind();
    // set uniforms
    int locDt = computeProgram->uniformLocation("dt");
    if (locDt >= 0) computeProgram->setUniformValue(locDt, dt);
    int locN = computeProgram->uniformLocation("numParticles");
    if (locN >= 0) computeProgram->setUniformValue(locN, numParticles);

    // On vérifie que le SSBO est bien bindé à l'index 0 utilisé dans le shader
    gl43->glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, ssbo);

    // dispatch -- on utilise des groupes de 256 threads
    const GLuint localSize = 256u;
    GLuint groups = (numParticles + localSize - 1u) / localSize;
    gl43->glDispatchCompute(groups, 1, 1);

    // On vérifie que les écritures du compute shader sont terminées avant de draw
    gl43->glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT | GL_VERTEX_ATTRIB_ARRAY_BARRIER_BIT);

    computeProgram->release();

    // On utilise le SSBO comme source de données pour le rendu
    gl43->glBindBuffer(GL_ARRAY_BUFFER, ssbo);
    gl43->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GpuParticle), reinterpret_cast<const void*>(0));
    gl43->glEnableVertexAttribArray(0);

    program->bind();

    // Bind texture to unit 0 if available
    if (texture) {
        glActiveTexture(GL_TEXTURE0);
        texture->bind(0);
    }
    
    QMatrix4x4 mvp = m_camera.projectionMatrix() * m_camera.viewMatrix();
    program->setUniformValue(matrixUniform, mvp);

    glDrawArrays(GL_POINTS, 0, numParticles);

    if (texture) texture->release();
    program->release();

    // Unbind array buffer
    gl43->glBindBuffer(GL_ARRAY_BUFFER, 0);
}

ParticleSystemWindow::~ParticleSystemWindow()
{
    // On vérifie qu'on a un contexte OpenGL courant avant de supprimer les ressources GL
    if (m_context) {
        m_context->makeCurrent(this);
    }

    if (ssbo) {
        gl43->glDeleteBuffers(1, &ssbo);
        ssbo = 0;
    }

    delete computeProgram; computeProgram = nullptr;
    delete program; program = nullptr;
    delete texture; texture = nullptr;

    if (m_context) {
        m_context->doneCurrent();
        delete m_context;
        m_context = nullptr;
    }
}
