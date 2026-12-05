#include "DeferredLighting.h"

#include "Assets.h"

DeferredLighting::~DeferredLighting()
{
    if (m_emptyVertexArray != 0)
    {
        glDeleteVertexArrays(1, &m_emptyVertexArray);
        m_emptyVertexArray = 0;
    }
}

void DeferredLighting::Initialize()
{
    m_shader.LoadFromFiles(
        Assets::Get("shaders/fullscreen.vert").string(),
        Assets::Get("shaders/lighting.frag").string());

    glGenVertexArrays(1, &m_emptyVertexArray);
}

void DeferredLighting::Apply(const Gbuffer& gbuffer, const LightingParams& params)
{
    if (m_emptyVertexArray == 0 || !gbuffer.IsValid())
    {
        return;
    }

    m_shader.Bind();
    m_shader.SetInt("gAlbedo", 0);
    m_shader.SetInt("gNormal", 1);
    m_shader.SetInt("gEmissive", 2);
    m_shader.SetInt("gDepth", 3);
    m_shader.SetInt("gShadowMap", 4);
    m_shader.SetInt("gAo", 5);
    m_shader.SetMat4("uLightViewProjection", params.lightViewProjection);
    m_shader.SetMat4("uInverseViewProjection", params.inverseViewProjection);
    m_shader.SetVec3("uCameraPosition", params.cameraPosition);
    m_shader.SetVec3("uLightDirection", params.lightDirection);
    m_shader.SetVec3("uFogColor", params.fogColor);
    m_shader.SetFloat("uShadowNormalOffset", params.shadowNormalOffset);
    m_shader.SetFloat("uFogDensity", params.fogDensity);
    m_shader.SetFloat("uSunIntensity", params.sunIntensity);
    m_shader.SetInt("uDebugView", params.debugView);

    // (2) 텍스처 4장을 유닛 0~3에 바인딩
    const GLuint textures[6] = {
        gbuffer.AlbedoTexture(),
        gbuffer.NormalTexture(),
        gbuffer.EmissiveTexture(),
        gbuffer.DepthTexture(),
        params.shadowTexture,
        params.aoTexture,
    };
    for (int i = 0; i < 6; ++i)
    {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, textures[i]);
    }

    // (3) 풀스크린 삼각형 그리기
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    const GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    glBindVertexArray(m_emptyVertexArray);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glBindVertexArray(0);

    // (4) 정리: 텍스처 풀기, 상태 되돌리기
    for (int i = 5; i >= 0; --i)
    {
        glActiveTexture(GL_TEXTURE0 + i);
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    if (cullWasEnabled)  glEnable(GL_CULL_FACE);
    if (blendWasEnabled) glEnable(GL_BLEND);
    Shader::Unbind();
}