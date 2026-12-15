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

#include "d3d11_test.h"

RD_TEST(D3D11_Resource_Usage, D3D11GraphicsTest)
{
  static constexpr const char *Description = "Test resource usage in a variety of scenarios.";

  std::string vertex = R"EOSHADER(

struct vertin
{
    float3 pos : POSITION;
    float4 col : COLOR0;
    float2 uv : TEXCOORD0;
};

struct v2f
{
    float4 pos : SV_POSITION;
    float4 col : COLOR0;
    float2 uv : TEXCOORD0;
};

struct Data
{
    float4 data;
};

ByteAddressBuffer usedSRV : register(t0);
RWStructuredBuffer<Data> usedUAV : register(u2);
cbuffer UsedCBV : register(b0)
{
    Data usedCBV;
};

v2f main(vertin IN)
{
    v2f OUT = (v2f)0;

    int ZERO = floor(abs(IN.pos.x)/(abs(IN.pos.x)+1.0e-6f));
    int ONE = ZERO + 1;

    OUT.pos = float4(IN.pos.xyz, 1);
    OUT.col = IN.col;
    OUT.uv = IN.uv;

    OUT.col += usedCBV.data;
    OUT.col += asfloat(usedSRV.Load(ONE));
    OUT.col += usedUAV[ONE].data;
    OUT.col /= 100.0;

    return OUT;
}

)EOSHADER";

  std::string pixel = R"EOSHADER(

struct v2f
{
    float4 pos : SV_POSITION;
    float4 col : COLOR0;
    float2 uv : TEXCOORD0;
};

struct Data
{
    float4 data;
};

cbuffer Cbv : register(b0)
{
    Data cbv;
};
cbuffer UnusedCBV : register(b1)
{
    Data unusedCBV;
};

Texture2D<float4> smiley : register(t0);
Texture2D<float4> unusedTexture : register(t1);

RWBuffer<float4> buffer : register(u3);
RWBuffer<float4> unusedBuffer : register(u4);

SamplerState usedSampler : register(s0);
SamplerState unusedSampler : register(s1);

float4 main(v2f IN) : SV_Target0
{
    float4 col;

    col = IN.col;
    col *= smiley.Sample(usedSampler, IN.uv);
    col *= buffer[IN.uv.x];
    col *= buffer[IN.uv.y];
    col += cbv.data;
    col /= 128.0;

    return col;
}

)EOSHADER";

  std::string compute = R"EOSHADER(

struct Data
{
    float4 data;
};

cbuffer Cbv : register(b0)
{
    Data cbv;
};
cbuffer UnusedCBV : register(b1)
{
    Data unusedCBV;
};

Texture2D<float4> smiley : register(t0);
Texture2D<float4> unusedTexture : register(t1);
Texture2D<float4> nullSRV : register(t2);

RWBuffer<float4> buffer : register(u6);
RWBuffer<float4> unusedBuffer : register(u7);

[numthreads(1,1,1)]
void main(int3 gid : SV_GroupID)
{
    int ZERO = floor(gid.x/(gid.x+1.0e-6f));
    int ONE = ZERO + 1;

    buffer[ZERO] = ONE.xxxx;
    buffer[ONE] = ZERO.xxxx;
    buffer[ZERO] += cbv.data;
    buffer[ONE] += smiley.Load(int3(ONE, ZERO, 0));
    buffer[ONE] += nullSRV.Load(int3(ONE, ZERO, 0));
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
    RSSetViewport({viewXY.x, viewXY.y, sqSize, sqSize, 0.0f, 1.0f});
  }

  int main()
  {
    mutedMessages.push_back(D3D11_MESSAGE_ID_DEVICE_CSSETSHADERRESOURCES_HAZARD);
    mutedMessages.push_back(D3D11_MESSAGE_ID_DEVICE_CSSETUNORDEREDACCESSVIEWS_HAZARD);

    feature_level = D3D_FEATURE_LEVEL_11_1;

    // initialise, create window, create device, etc
    if(!Init())
      return 3;

    ID3DBlobPtr vsblob = Compile(vertex, "main", "vs_5_0");
    ID3DBlobPtr psblob = Compile(pixel, "main", "ps_5_0");
    ID3DBlobPtr csblob = Compile(compute, "main", "cs_5_0");

    CreateDefaultInputLayout(vsblob);

    ID3D11VertexShaderPtr vs = CreateVS(vsblob);
    SetDebugName(vs, L"Vertex Shader");
    ID3D11PixelShaderPtr ps = CreatePS(psblob);
    SetDebugName(ps, L"Pixel Shader");
    ID3D11ComputeShaderPtr cs = CreateCS(csblob);
    SetDebugName(cs, L"Compute Shader");

    ID3D11BufferPtr vb = MakeBuffer().Vertex().Mappable().Data(DefaultTri);
    SetDebugName(vb, L"Vertex Buffer");
    ID3D11BufferPtr unusedVb = MakeBuffer().Vertex().Mappable().Data(DefaultTri);
    SetDebugName(unusedVb, "Unused Vertex Buffer");

    std::vector<uint16_t> idxData;
    idxData.resize(16);
    for(size_t i = 0; i < 16; ++i)
      idxData[i] = (uint16_t)i;
    ID3D11BufferPtr ib = MakeBuffer().Index().Mappable().Data(idxData);
    SetDebugName(ib, "Index Buffer");
    for(size_t i = 0; i < 16; ++i)
      idxData[i] = 0xFFFF;
    ID3D11BufferPtr unusedIb = MakeBuffer().Index().Mappable().Data(idxData);
    SetDebugName(unusedIb, "Unused Index Buffer");

    struct Data
    {
      Vec4f data;
    };
    Data datas[16];
    datas[0].data = {16.0f, 32.0f, 64.0f, 128.0f};

    // ByteAddressBuffer usedSRV : register(t0);
    ID3D11BufferPtr usedSRVBuffer = MakeBuffer().ByteAddressed().SRV().Data(datas);
    SetDebugName(usedSRVBuffer, "VS SRV Buffer");
    ID3D11ShaderResourceViewPtr usedSRV = MakeSRV(usedSRVBuffer).Format(DXGI_FORMAT_R32_TYPELESS);
    SetDebugName(usedSRV, "VS SRV View");

    // RWStructuredBuffer<Data> usedUAV : register(u2);
    ID3D11BufferPtr vsUAVBuffer = MakeBuffer().Structured(sizeof(Data)).UAV().Data(datas);
    SetDebugName(vsUAVBuffer, "VS UAV Buffer");
    ID3D11UnorderedAccessViewPtr vsUAV = MakeUAV(vsUAVBuffer);
    SetDebugName(vsUAV, "VS UAV View");
    // RWBuffer<float4> buffer : register(u3);
    ID3D11BufferPtr psUAVBuffer = MakeBuffer().UAV().Data(datas);
    SetDebugName(psUAVBuffer, "PS UAV Buffer");
    ID3D11UnorderedAccessViewPtr psUAV = MakeUAV(psUAVBuffer).Format(DXGI_FORMAT_R32G32B32A32_FLOAT);
    SetDebugName(psUAV, "PS UAV View");
    // RWBuffer<float4> unusedBuffer : register(u4);
    ID3D11BufferPtr psUnusedUAVBuffer = MakeBuffer().UAV().Data(datas);
    SetDebugName(psUnusedUAVBuffer, "PS Unused UAV Buffer");
    ID3D11UnorderedAccessViewPtr psUnusedUAV =
        MakeUAV(psUnusedUAVBuffer).Format(DXGI_FORMAT_R32G32B32A32_FLOAT);
    SetDebugName(psUnusedUAV, "PS Unused UAV View");

    // cbuffer UsedCBV : register(b0)
    ID3D11BufferPtr vsCBVBuffer = MakeBuffer().Constant().Data(datas);
    SetDebugName(vsCBVBuffer, "VS CBV");

    // cbuffer Cbv : register(b0)
    ID3D11BufferPtr psCBVBuffer = MakeBuffer().Constant().Data(datas);
    SetDebugName(psCBVBuffer, "PS CBV");
    // cbuffer UnusedCBV : register(b1)
    ID3D11BufferPtr psUnusedCBVBuffer = MakeBuffer().Constant().Data(datas);
    SetDebugName(psUnusedCBVBuffer, "PS Unused CBV");

    ID3D11BufferPtr csCBVBuffer = MakeBuffer().Constant().Data(datas);
    SetDebugName(csCBVBuffer, "CS CBV");
    // cbuffer UnusedCBV : register(b1)
    ID3D11BufferPtr csUnusedCBVBuffer = MakeBuffer().Constant().Data(datas);
    SetDebugName(csUnusedCBVBuffer, "CS Unused CBV");

    D3D11_SAMPLER_DESC samp = {};
    samp.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    samp.AddressU = D3D11_TEXTURE_ADDRESS_WRAP;
    samp.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    samp.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;

    ID3D11SamplerStatePtr sampler = MakeSampler();
    SetDebugName(sampler, "Sampler");
    ID3D11SamplerStatePtr unusedSampler =
        MakeSampler().Filter(D3D11_FILTER_COMPARISON_MIN_MAG_MIP_LINEAR).Comparison(D3D11_COMPARISON_LESS);
    SetDebugName(unusedSampler, "Unused Sampler");
    ID3D11SamplerState *samplers[] = {sampler, unusedSampler};

    // Texture2D<float4> smiley : register(t0);
    Texture rgba8;
    LoadXPM(SmileyTexture, rgba8);
    ID3D11Texture2DPtr smileyTexture =
        MakeTexture(DXGI_FORMAT_R8G8B8A8_UNORM, rgba8.width, rgba8.height).SRV();
    SetDebugName(smileyTexture, "Smiley Texture");
    ID3D11ShaderResourceViewPtr smileyView =
        MakeSRV(smileyTexture).Format(DXGI_FORMAT_R8G8B8A8_UNORM);
    SetDebugName(smileyView, "Smiley View");
    ctx->UpdateSubresource(smileyTexture, 0, NULL, rgba8.data.data(),
                           rgba8.width * sizeof(uint32_t), 0);
    // Texture2D<float4> unusedTexture : register(t1);
    ID3D11Texture2DPtr unusedSRV = MakeTexture(DXGI_FORMAT_R8G8B8A8_UNORM, 48, 48).Mips(1).SRV();
    SetDebugName(unusedSRV, "Unused Texture");
    ID3D11ShaderResourceViewPtr unusedSRVView = MakeSRV(unusedSRV);
    SetDebugName(unusedSRVView, "Unused SRV View");

    D3D11_DRAW_INDEXED_INSTANCED_INDIRECT_ARGS indirectData;
    indirectData.InstanceCount = 2;
    indirectData.StartIndexLocation = 0;
    indirectData.BaseVertexLocation = 0;
    indirectData.IndexCountPerInstance = 3;

    ID3D11BufferPtr indirectBuffer =
        MakeBuffer().Indirect().Size(sizeof(indirectData)).Data(&indirectData);
    SetDebugName(indirectBuffer, "Indirect Buffer");

    // RWBuffer<float4> buffer : register(u6);
    ID3D11BufferPtr csUAVBuffer = MakeBuffer().UAV().SRV().Data(datas);
    SetDebugName(csUAVBuffer, "CS UAV Buffer");
    ID3D11UnorderedAccessViewPtr csUAV = MakeUAV(csUAVBuffer).Format(DXGI_FORMAT_R32G32B32A32_FLOAT);
    SetDebugName(csUAV, "CS UAV View");
    // RWBuffer<float4> unusedBuffer : register(u7);
    ID3D11BufferPtr csUnusedUAVBuffer = MakeBuffer().UAV().Data(datas);
    SetDebugName(csUnusedUAVBuffer, "CS Unused UAV Buffer");
    ID3D11UnorderedAccessViewPtr csUnusedUAV =
        MakeUAV(csUnusedUAVBuffer).Format(DXGI_FORMAT_R32G32B32A32_FLOAT);
    SetDebugName(csUnusedUAV, "CS Unused UAV View");

    ID3D11ShaderResourceViewPtr wontBindSRV =
        MakeSRV(csUAVBuffer).Format(DXGI_FORMAT_R32G32B32A32_FLOAT);
    SetDebugName(wontBindSRV, "Already Bound For Write SRV");

    sqSize = float(screenHeight) / 2.0f;

    ID3DDeviceContextStatePtr savedState;
    ID3DDeviceContextStatePtr blankState;

    D3D_FEATURE_LEVEL feat11 = D3D_FEATURE_LEVEL_11_0;
    CHECK_HR(dev1->CreateDeviceContextState(0, &feat11, 1, D3D11_SDK_VERSION,
                                            __uuidof(ID3D11Device), NULL, &savedState));
    CHECK_HR(dev1->CreateDeviceContextState(0, &feat11, 1, D3D11_SDK_VERSION,
                                            __uuidof(ID3D11Device), NULL, &blankState));

    while(Running())
    {
      viewXY.x = 0.0f;
      viewXY.y = 0.0f;

      setMarker("Resource Usage: Start");

      ClearRenderTargetView(bbRTV, {0.2f, 0.2f, 0.2f, 1.0f});

      ID3D11Buffer *vbs[] = {vb, unusedVb};
      UINT strides[] = {sizeof(DefaultA2V), sizeof(DefaultA2V)};
      UINT offsets[] = {0, 0};
      ctx->IASetVertexBuffers(0, 2, vbs, strides, offsets);
      ctx->IASetVertexBuffers(1, 1, vbs + 1, strides, offsets);
      ctx->IASetIndexBuffer(unusedIb, DXGI_FORMAT_R16_UINT, 0);
      ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
      ctx->IASetInputLayout(defaultLayout);

      // RWStructuredBuffer<Data> usedUAV : register(u2);
      // RWBuffer<float4> buffer : register(u3);
      // RWBuffer<float4> unusedBuffer : register(u4);
      ID3D11UnorderedAccessView *uavs[] = {vsUAV, psUAV, psUnusedUAV};
      ctx->OMSetRenderTargetsAndUnorderedAccessViews(1, &bbRTV.GetInterfacePtr(), NULL, 2, 3, uavs,
                                                     NULL);

      RSSetViewport({viewXY.x, viewXY.y, sqSize, sqSize, 0.0f, 1.0f});

      ctx->VSSetShader(vs, NULL, 0);
      ctx->PSSetShader(ps, NULL, 0);

      // ByteAddressBuffer usedSRV : register(t0);
      ctx->VSSetShaderResources(0, 1, &usedSRV.GetInterfacePtr());
      // cbuffer usedCBV : register(b0)
      ctx->VSSetConstantBuffers(0, 1, &vsCBVBuffer.GetInterfacePtr());

      // cbuffer Cbv : register(b0)
      // cbuffer UnusedCBV : register(b1)
      ID3D11Buffer *psCbvs[] = {psCBVBuffer, psUnusedCBVBuffer};
      ctx->PSSetConstantBuffers(0, 2, psCbvs);

      // Texture2D<float4> smiley : register(t0);
      // Texture2D<float4> unusedTexture : register(t1);
      ID3D11ShaderResourceView *psSrvs[] = {smileyView, unusedSRVView};
      ctx->PSSetShaderResources(0, 2, psSrvs);

      // SamplerState usedSampler : register(s0);
      // SamplerState unusedSampler : register(s1);
      ctx->PSSetSamplers(0, 2, samplers);

      setMarker("Draw");
      ctx->Draw(3, 0);
      NextTest();

      ctx->IASetIndexBuffer(ib, DXGI_FORMAT_R16_UINT, 0);
      ctx->DrawIndexed(3, 0, 0);
      NextTest();

      setMarker("Indirect");
      ctx->DrawIndexedInstancedIndirect(indirectBuffer, 0);
      NextTest();

      setMarker("Draw After Indirect");
      ctx->DrawIndexed(3, 0, 0);
      NextTest();

      ctx1->SwapDeviceContextState(blankState, &savedState);
      ctx1->SwapDeviceContextState(savedState, NULL);
      savedState = NULL;

      ctx->ClearState();

      ctx->CSSetShader(cs, NULL, 0);

      // cbuffer Cbv : register(b0)
      // cbuffer UnusedCBV : register(b1)
      ID3D11Buffer *csCbvs[] = {csCBVBuffer, csUnusedCBVBuffer};
      ctx->CSSetConstantBuffers(0, 2, csCbvs);
      ctx->CSSetConstantBuffers(1, 1, csCbvs + 1);

      // RWBuffer<float4> buffer : register(u6);
      // RWBuffer<float4> unusedBuffer : register(u7);
      ID3D11UnorderedAccessView *csUAVS[] = {csUAV, csUnusedUAV};
      ctx->CSSetUnorderedAccessViews(6, 2, csUAVS, NULL);

      // Texture2D<float4> smiley : register(t0);
      // Texture2D<float4> unusedTexture : register(t1);
      // Texture2D<float4> nullSRV : register(t2);
      ID3D11ShaderResourceView *csSrvs[] = {smileyView, unusedSRVView, wontBindSRV};
      ctx->CSSetShaderResources(0, 1, csSrvs);
      ctx->CSSetShaderResources(1, 1, csSrvs + 1);
      ctx->CSSetShaderResources(2, 1, csSrvs + 2);
      ID3D11UnorderedAccessView *nullCsUAVs[] = {NULL};
      ctx->CSSetUnorderedAccessViews(6, 1, nullCsUAVs, NULL);
      ctx->CSSetShaderResources(0, 3, csSrvs);
      ctx->CSSetShaderResources(2, 1, csSrvs + 2);
      ctx->CSSetUnorderedAccessViews(6, 1, csUAVS, NULL);

      setMarker("Dispatch");
      ctx->Dispatch(1, 1, 1);

      setMarker("Resource Usage: End");

      Present();
    }

    return 0;
  }
};

REGISTER_TEST();
