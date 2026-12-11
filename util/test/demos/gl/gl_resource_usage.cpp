/******************************************************************************
 * The MIT License (MIT)
 *
 * Copyright (c) 2026 Baldur Karlsson
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 ******************************************************************************/

#include "gl_test.h"

RD_TEST(GL_Resource_Usage, OpenGLGraphicsTest)
{
  static constexpr const char *Description = "Test resource usage in a variety of scenarios.";

  std::string vertex = R"EOSHADER(

#version 430 core

layout(location = 0) in vec3 Position;
layout(location = 1) in vec4 Color;
layout(location = 2) in vec2 UV;

layout(binding = 0) uniform sampler2D usedSRV;
layout(binding = 1) uniform sampler2D unUsedSRV;

layout(binding = 2, std430) buffer VSUsedUAV {
    vec4 vsUsedUAV[];
};

layout(binding = 3, std430) buffer VSUnUsedUAV {
    vec4 vsUnUsedUAV[];
};

layout(binding = 0, std140) uniform UsedCBV
{
    vec4 data;
} usedCBV;

layout(binding = 1, std140) uniform UnUsedCBV
{
    vec4 data;
} unUsedCBV;

out v2f_block
{
    vec4 pos;
    vec4 col;
    vec4 uv; 
} vertOut;

void main()
{
    int ZERO = int(floor(abs(Position.x)/(abs(Position.x)+1.0e-6f)));
    int ONE = ZERO + 1;

    vertOut.pos = vec4(Position.xyz, 1);
    gl_Position = vertOut.pos;
    vertOut.uv = vec4(UV.xy, 0, 1);
    vertOut.col = Color;

    vertOut.col += usedCBV.data;
    vertOut.col += texelFetch(usedSRV, ivec2(ONE, ZERO), 0);
    vertOut.col += vsUsedUAV[ONE];
    vertOut.col /= 100.0;
}

)EOSHADER";

  std::string pixel = R"EOSHADER(

#version 430 core

in v2f_block
{
    vec4 pos;
    vec4 col;
    vec4 uv; 
} vertIn;

layout(location = 0) out vec4 Color;

layout(binding = 4, std430) buffer FSUsedUAV {
    vec4 fsUsedUAV[];
};

layout(binding = 5, std430) buffer FSUnUsedUAV {
    vec4 fsUnUsedUAV[];
};

layout(binding = 0, std140) uniform UsedCBV
{
    vec4 data;
} usedCBV;

layout(binding = 1, std140) uniform UnUsedCBV
{
    vec4 data;
} unUsedCBV;

layout(binding = 0) uniform sampler2D usedSRV;
layout(binding = 1) uniform sampler2D unUsedSRV;

void main()
{
	Color = vertIn.col;

    Color *= texture(usedSRV, vertIn.uv.xy);
    Color *= fsUsedUAV[int(vertIn.uv.x)];
    Color *= fsUsedUAV[int(vertIn.uv.y)];
    Color += usedCBV.data;
    Color /= 128.0;
}

)EOSHADER";

  std::string compute = R"EOSHADER(

#version 430 core

layout(binding = 0) uniform sampler2D usedSRV;
layout(binding = 1) uniform sampler2D unUsedSRV;
layout(binding = 2) uniform sampler2D nullSRV;

layout(binding = 6, std430) buffer CSUsedUAV {
    vec4 csUsedUAV[];
};

layout(binding = 7, std430) buffer CSUnUsedUAV {
    vec4 csUnUsedUAV[];
};

layout(binding = 0, std140) uniform UsedCBV
{
    vec4 data;
} usedCBV;

layout(binding = 1, std140) uniform UnUsedCBV
{
    vec4 data;
} unUsedCBV;

layout(local_size_x = 1, local_size_y = 1, local_size_z = 1) in;

void main()
{
    int ZERO = int(floor(gl_WorkGroupID.x/(gl_WorkGroupID.x+1.0e-6f)));
    int ONE = ZERO + 1;

    csUsedUAV[ZERO] = ONE.xxxx;
    csUsedUAV[ONE] = ZERO.xxxx;
    csUsedUAV[ZERO] += usedCBV.data;
    csUsedUAV[ONE] += texelFetch(usedSRV, ivec2(ONE, ZERO), 0);
    csUsedUAV[ONE] += texelFetch(nullSRV, ivec2(ONE, ZERO), 0);
}

)EOSHADER";

  float sqSize;
  Vec2f viewXY;

  void NextTest()
  {
    viewXY.x += sqSize;

    if(viewXY.x + sqSize >= (float)screenWidth)
    {
      viewXY.x = 0.0f;
      viewXY.y += sqSize;
    }
    glViewport(GLint(viewXY.x), GLint(viewXY.y), GLsizei(sqSize), GLsizei(sqSize));
  }

  int main()
  {
    // initialise, create window, create context, etc
    if(!Init())
      return 3;

    GLuint vao = MakeVAO();
    glBindVertexArray(vao);

    GLuint vb = MakeBuffer();
    glBindBuffer(GL_ARRAY_BUFFER, vb);
    glBufferData(GL_ARRAY_BUFFER, sizeof(DefaultTri), DefaultTri, GL_STATIC_DRAW);
    glObjectLabel(GL_BUFFER, vb, -1, "Vertex Buffer");

    ConfigureDefaultVAO();

    GLuint program = MakeProgram(vertex, pixel);
    glObjectLabel(GL_PROGRAM, program, -1, "Default Program");
    GLuint csProgram = MakeProgram(compute);
    glObjectLabel(GL_PROGRAM, csProgram, -1, "CS Program");

    float col[] = {0.2f, 0.2f, 0.2f, 1.0f};
    float textureColourData[4 * 4 * 4];
    for(int i = 0; i < 4 * 4; ++i)
    {
      for(int c = 0; c < 4; ++c)
        textureColourData[i * 4 + c] = col[c];
    }

    Texture rgba8;
    LoadXPM(SmileyTexture, rgba8);

    GLuint usedSRV = MakeTexture();
    glBindTexture(GL_TEXTURE_2D, usedSRV);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, rgba8.width, rgba8.height);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, rgba8.width, rgba8.height, GL_RGBA, GL_UNSIGNED_BYTE,
                    rgba8.data.data());
    glObjectLabel(GL_TEXTURE, usedSRV, -1, "UsedSRV Texture");

    GLuint unUsedSRV = MakeTexture();
    glBindTexture(GL_TEXTURE_2D, unUsedSRV);
    glTexStorage2D(GL_TEXTURE_2D, 1, GL_RGBA8, 64, 64);
    glObjectLabel(GL_TEXTURE, unUsedSRV, -1, "UnUsedSRV Texture");

    uint16_t indices[] = {0, 1, 2};

    GLuint ib = MakeBuffer();
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ib);
    glBufferStorage(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, 0);
    glObjectLabel(GL_BUFFER, ib, -1, "Index Buffer");

    struct DrawElementsIndirectCommand
    {
      uint32_t count;
      uint32_t instanceCount;
      uint32_t firstIndex;
      uint32_t baseVertex;
      uint32_t baseInstance;
    };

    DrawElementsIndirectCommand indirectData;
    indirectData.count = 3;
    indirectData.instanceCount = 2;
    indirectData.firstIndex = 0;
    indirectData.baseVertex = 0;
    indirectData.baseInstance = 0;

    GLuint indirect = MakeBuffer();
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, indirect);
    glBufferStorage(GL_DRAW_INDIRECT_BUFFER, sizeof(indirectData), &indirectData, 0);
    glObjectLabel(GL_BUFFER, indirect, -1, "Indirect Buffer");

    const Vec4f data = {16.0f, 32.0f, 64.0f, 128.0f};
    GLuint vsUsedUAV = MakeBuffer();
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, vsUsedUAV);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(data), &data, GL_STATIC_DRAW);
    glObjectLabel(GL_BUFFER, vsUsedUAV, -1, "VS UsedUAV Buffer");

    GLuint fsUsedUAV = MakeBuffer();
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, fsUsedUAV);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(data), &data, GL_STATIC_DRAW);
    glObjectLabel(GL_BUFFER, fsUsedUAV, -1, "FS UsedUAV Buffer");

    GLuint csUsedUAV = MakeBuffer();
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, csUsedUAV);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(data), &data, GL_STATIC_DRAW);
    glObjectLabel(GL_BUFFER, csUsedUAV, -1, "CS UsedUAV Buffer");

    const Vec4f empty = {};
    GLuint vsUnUsedUAV = MakeBuffer();
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, vsUnUsedUAV);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(empty), &empty, GL_STATIC_DRAW);
    glObjectLabel(GL_BUFFER, vsUnUsedUAV, -1, "VS UnUsedUAV Buffer");

    GLuint fsUnUsedUAV = MakeBuffer();
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, fsUnUsedUAV);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(empty), &empty, GL_STATIC_DRAW);
    glObjectLabel(GL_BUFFER, fsUnUsedUAV, -1, "FS UnUsedUAV Buffer");

    GLuint csUnUsedUAV = MakeBuffer();
    glBindBuffer(GL_SHADER_STORAGE_BUFFER, csUnUsedUAV);
    glBufferData(GL_SHADER_STORAGE_BUFFER, sizeof(empty), &empty, GL_STATIC_DRAW);
    glObjectLabel(GL_BUFFER, csUnUsedUAV, -1, "CS UnUsedUAV Buffer");

    GLuint usedCBV = MakeBuffer();
    glBindBuffer(GL_UNIFORM_BUFFER, usedCBV);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(data), &data, GL_STATIC_DRAW);
    glObjectLabel(GL_BUFFER, usedCBV, -1, "UsedCBV Buffer");

    GLuint unUsedCBV = MakeBuffer();
    glBindBuffer(GL_UNIFORM_BUFFER, unUsedCBV);
    glBufferData(GL_UNIFORM_BUFFER, sizeof(data), &data, GL_STATIC_DRAW);
    glObjectLabel(GL_BUFFER, unUsedCBV, -1, "UnUsedCBV Buffer");

    GLuint sampler = 0;
    glGenSamplers(1, &sampler);

    sqSize = float(screenHeight) / 2.0f;

    while(Running())
    {
      viewXY.x = 0.0f;
      viewXY.y = 0.0f;

      setMarker("Resource Usage: Start");

      glClearBufferfv(GL_COLOR, 0, col);

      // layout(binding = 2, std430) buffer VSUsedUAV
      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, vsUsedUAV);
      // layout(binding = 3, std430) buffer VSUnUsedUAV
      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3, vsUnUsedUAV);
      // layout(binding = 4, std430) buffer FSUsedUAV
      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 4, fsUsedUAV);
      // layout(binding = 5, std430) buffer FSUnUsedUAV
      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 5, fsUnUsedUAV);

      // layout(binding = 0, std140) uniform UsedCBV
      glBindBufferBase(GL_UNIFORM_BUFFER, 0, usedCBV);
      // layout(binding = 1, std140) uniform UnUsedCBV
      glBindBufferBase(GL_UNIFORM_BUFFER, 1, unUsedCBV);

      // layout(binding = 0) uniform sampler2D usedSRV;
      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, usedSRV);
      // layout(binding = 1) uniform sampler2D unUsedSRV;
      glActiveTexture(GL_TEXTURE1);
      glBindTexture(GL_TEXTURE_2D, unUsedSRV);

      glBindVertexArray(vao);

      glUseProgram(program);

      glViewport(GLint(viewXY.x), GLint(viewXY.y), GLsizei(sqSize), GLsizei(sqSize));

      setMarker("Draw");
      glDrawArrays(GL_TRIANGLES, 0, 3);
      NextTest();
      glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, 0);
      NextTest();

      setMarker("Indirect");
      glDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_SHORT, 0);
      NextTest();

      setMarker("Draw After Indirect");
      glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, 0);
      NextTest();

      setMarker("Dispatch");
      glUseProgram(csProgram);

      // layout(binding = 6, std430) buffer CSUsedUAV
      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 6, csUsedUAV);
      // layout(binding = 7, std430) buffer CSUnUsedUAV
      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 7, csUnUsedUAV);

      // layout(binding = 0, std140) uniform UsedCBV
      glBindBufferBase(GL_UNIFORM_BUFFER, 0, usedCBV);
      // layout(binding = 1, std140) uniform UnUsedCBV
      glBindBufferBase(GL_UNIFORM_BUFFER, 1, unUsedCBV);

      // layout(binding = 0) uniform sampler2D usedSRV;
      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, usedSRV);
      // layout(binding = 1) uniform sampler2D unUsedSRV;
      glActiveTexture(GL_TEXTURE1);
      glBindTexture(GL_TEXTURE_2D, unUsedSRV);
      // layout(binding = 2) uniform sampler2D nullSRV;
      glActiveTexture(GL_TEXTURE2);
      glBindTexture(GL_TEXTURE_2D, 0);

      glBindSampler(0, sampler);
      glSamplerParameteri(sampler, GL_TEXTURE_WRAP_R, GL_REPEAT);
      glSamplerParameteri(sampler, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

      glDispatchCompute(1, 1, 1);

      glBindSampler(0, 0);

      setMarker("Resource Usage: End");

      Present();
    }

    return 0;
  }
};

REGISTER_TEST();
