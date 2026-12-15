from typing import List, Tuple

import renderdoc as rd
import rdtest

class D3D11_Resource_Usage(rdtest.Resource_Usage):
    internal = False
    demos_test_name = 'D3D11_Resource_Usage'

    def check_capture(self):
        super(D3D11_Resource_Usage, self).check_capture()

        # Walk the actions finding all the Dispatch, Draw, DrawIndexed, DrawIndirect, DrawIndirectCount
        drawEIDs: List[int] = []
        indexedEIDs: List[int] = []
        dispatchEIDs: List[int] = []
        indirectEIDs: List[int] = []
        submitEIDs: List[int] = []
        omSetRenderTargetsUAVs: List[int] = []
        iaSetInputLayouts: List[int] = []
        iaSetVertexBuffers: List[int] = []
        iaSetIndexBuffers: List[int] = []
        vsSetShaders: List[int] = []
        psSetShaders: List[int] = []
        csSetShaders: List[int] = []
        vsSetSamplers: List[int] = []
        psSetSamplers: List[int] = []
        vsSetShaderResources: List[int] = []
        psSetShaderResources: List[int] = []
        csSetShaderResources: List[int] = []
        vsSetConstantBuffers: List[int] = []
        psSetConstantBuffers: List[int] = []
        csSetConstantBuffers: List[int] = []
        csSetUnorderedAccessViews: List[int] = []
        setMarkers: List[int] = []
        resourceBarriers: List[int] = []
        clearRenderTargetViews: List[int] = []
        clearStates: List[int] = []
        swapDeviceContextStates: List[int] = []

        self.markerStart = self.find_action("Resource Usage: Start").eventId
        self.markerEnd = self.find_action("Resource Usage: End").eventId

        while len(self.actions) > 0:
            action = self.actions.pop(0)
            self.actions += action.children
            flags = action.flags
            if flags & rd.ActionFlags.Drawcall:
                drawEIDs.append(action.eventId)
            if flags & rd.ActionFlags.Indexed:
                indexedEIDs.append(action.eventId)
            if flags & rd.ActionFlags.Dispatch:
                dispatchEIDs.append(action.eventId)
            if flags & rd.ActionFlags.Indirect:
                indirectEIDs.append(action.eventId)
            for e in action.events:
                if e.eventId > self.markerEnd:
                    continue
                eventName = self.sdfile.chunks[e.chunkIndex].name
                if "OMSetRenderTargetsAndUnorderedAccessViews" in eventName:
                    omSetRenderTargetsUAVs.append(e.eventId)
                if "IASetInputLayout" in eventName:
                    iaSetInputLayouts.append(e.eventId)
                if "IASetVertexBuffers" in eventName:
                    iaSetVertexBuffers.append(e.eventId)
                if "IASetIndexBuffer" in eventName:
                    iaSetIndexBuffers.append(e.eventId)
                if "SetMarker" in eventName:
                    setMarkers.append(e.eventId)
                if "ExecuteCommandLists" in eventName:
                    submitEIDs.append(e.eventId)
                if "ResourceBarrier" in eventName:
                    resourceBarriers.append(e.eventId)
                if "SwapDeviceContextState" in eventName:
                    swapDeviceContextStates.append(e.eventId)
                if "ClearRenderTargetView" in eventName:
                    clearRenderTargetViews.append(e.eventId)
                if eventName.endswith("VSSetShader"):
                    vsSetShaders.append(e.eventId)
                if eventName.endswith("PSSetShader"):
                    psSetShaders.append(e.eventId)
                if eventName.endswith("CSSetShader"):
                    csSetShaders.append(e.eventId)
                if "VSSetSamplers" in eventName:
                    vsSetSamplers.append(e.eventId)
                if "PSSetSamplers" in eventName:
                    psSetSamplers.append(e.eventId)
                if "VSSetConstantBuffers" in eventName:
                    vsSetConstantBuffers.append(e.eventId)
                if "PSSetConstantBuffers" in eventName:
                    psSetConstantBuffers.append(e.eventId)
                if "CSSetConstantBuffers" in eventName:
                    csSetConstantBuffers.append(e.eventId)
                if "CSSetUnorderedAccessViews" in eventName:
                    csSetUnorderedAccessViews.append(e.eventId)
                if "VSSetShaderResources" in eventName:
                    vsSetShaderResources.append(e.eventId)
                if "PSSetShaderResources" in eventName:
                    psSetShaderResources.append(e.eventId)
                if "CSSetShaderResources" in eventName:
                    csSetShaderResources.append(e.eventId)
                if "ClearState" in eventName:
                    clearStates.append(e.eventId)

        drawEIDs = self.prune_and_sort(drawEIDs)
        indexedEIDs = self.prune_and_sort(indexedEIDs)
        dispatchEIDs = self.prune_and_sort(dispatchEIDs)
        indirectEIDs = self.prune_and_sort(indirectEIDs)
        submitEIDs = self.prune_and_sort(submitEIDs)
        setMarkers = self.prune_and_sort(setMarkers)
        omSetRenderTargetsUAVs = self.prune_and_sort(omSetRenderTargetsUAVs)
        iaSetInputLayouts = self.prune_and_sort(iaSetInputLayouts)
        iaSetVertexBuffers = self.prune_and_sort(iaSetVertexBuffers)
        iaSetIndexBuffers = self.prune_and_sort(iaSetIndexBuffers)
        vsSetSamplers = self.prune_and_sort(vsSetSamplers)
        psSetSamplers = self.prune_and_sort(psSetSamplers)
        vsSetShaders = self.prune_and_sort(vsSetShaders)
        vsSetShaderResources = self.prune_and_sort(vsSetShaderResources)
        vsSetConstantBuffers = self.prune_and_sort(vsSetConstantBuffers)
        psSetShaders = self.prune_and_sort(psSetShaders)
        psSetConstantBuffers = self.prune_and_sort(psSetConstantBuffers)
        csSetShaders = self.prune_and_sort(csSetShaders)
        csSetConstantBuffers = self.prune_and_sort(csSetConstantBuffers)
        csSetUnorderedAccessViews = self.prune_and_sort(csSetUnorderedAccessViews)
        resourceBarriers = self.prune_and_sort(resourceBarriers)
        clearRenderTargetViews = self.prune_and_sort(clearRenderTargetViews)
        clearStates = self.prune_and_sort(clearStates)
        swapDeviceContextStates = self.prune_and_sort(swapDeviceContextStates)

        action = self.find_action("Draw")
        self.set_event(action.eventId+1, False)
        defaultVS = self.controller.GetPipelineState().GetShader(rd.ShaderStage.Vertex)
        defaultPS = self.controller.GetPipelineState().GetShader(rd.ShaderStage.Pixel)

        action = self.find_action("Dispatch")
        self.set_event(action.eventId+1, False)
        defaultCS = self.controller.GetPipelineState().GetShader(rd.ShaderStage.Compute)

        with rdtest.log.auto_section("Checking Resource Usage"):
            for res in self.resources:
                expectedUsage: List[Tuple[int,rd.ResourceUsage]] = []
                if res.type == rd.ResourceType.DescriptorStore:
                    expectedUsage = []
                elif res.type == rd.ResourceType.Device:
                    expectedUsage = []
                elif res.type == rd.ResourceType.Queue:
                    expectedUsage += [(eid,rd.ResourceUsage.Submit) for eid in submitEIDs]
                    expectedUsage += [(eid,rd.ResourceUsage.Marker) for eid in setMarkers]
                    for i in range(self.markerStart, self.markerEnd+1):
                        expectedUsage += [(i,rd.ResourceUsage.Recorded)]
                elif res.type == rd.ResourceType.SwapchainImage:
                    expectedUsage += [(eid, rd.ResourceUsage.Barrier) for eid in resourceBarriers]
                    expectedUsage += [(eid, rd.ResourceUsage.Clear) for eid in clearRenderTargetViews]
                    expectedUsage += [(eid,rd.ResourceUsage.ColorTarget) for eid in drawEIDs]
                elif res.type == rd.ResourceType.View:
                    if res.name.startswith("Render Target View"):
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in omSetRenderTargetsUAVs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name.startswith("VS SRV View"):
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in vsSetShaderResources]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name.startswith("VS UAV View"):
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in omSetRenderTargetsUAVs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name.startswith("PS UAV View"):
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in omSetRenderTargetsUAVs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name.startswith("CS UAV View"):
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                        expectedUsage += [(csSetUnorderedAccessViews[0], rd.ResourceUsage.Bind)]
                        expectedUsage += [(csSetUnorderedAccessViews[1], rd.ResourceUsage.UnBind)]
                        expectedUsage += [(csSetUnorderedAccessViews[2], rd.ResourceUsage.Bind)]
                    elif res.name.startswith("CS Unused UAV View"):
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                        expectedUsage += [(csSetUnorderedAccessViews[0], rd.ResourceUsage.Bind)]
                    elif res.name.startswith("PS Unused UAV View"):
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in omSetRenderTargetsUAVs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name.startswith("Smiley View"):
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in psSetShaderResources]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                        expectedUsage += [(csSetShaderResources[0], rd.ResourceUsage.Bind)]
                        expectedUsage += [(csSetShaderResources[3], rd.ResourceUsage.UnBind)]
                        expectedUsage += [(csSetShaderResources[3], rd.ResourceUsage.Bind)]
                    elif res.name.startswith("Unused SRV View"):
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in psSetShaderResources]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                        expectedUsage += [(csSetShaderResources[1], rd.ResourceUsage.Bind)]
                        expectedUsage += [(csSetShaderResources[3], rd.ResourceUsage.UnBind)]
                        expectedUsage += [(csSetShaderResources[3], rd.ResourceUsage.Bind)]
                    elif res.name.startswith("Already Bound For Write SRV"):
                        expectedUsage += [(csSetShaderResources[3], rd.ResourceUsage.Bind)]
                        expectedUsage += [(csSetShaderResources[4], rd.ResourceUsage.UnBind)]
                        expectedUsage += [(csSetShaderResources[4], rd.ResourceUsage.Bind)]
                        expectedUsage += [(csSetUnorderedAccessViews[2], rd.ResourceUsage.UnBind)]
                elif res.type == rd.ResourceType.StateObject:
                    expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in iaSetInputLayouts]
                    expectedUsage += [(eid,rd.ResourceUsage.InputAssemblerLayout) for eid in drawEIDs]
                    expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                    expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                    expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                elif res.type == rd.ResourceType.Shader:
                    if res.resourceId == defaultVS:
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in vsSetShaders]
                        expectedUsage += [(eid,rd.ResourceUsage.VS_Shader) for eid in drawEIDs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.resourceId == defaultPS:
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in psSetShaders]
                        expectedUsage += [(eid,rd.ResourceUsage.PS_Shader) for eid in drawEIDs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.resourceId == defaultCS:
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in csSetShaders]
                        expectedUsage += [(eid,rd.ResourceUsage.CS_Shader) for eid in dispatchEIDs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                elif res.type == rd.ResourceType.Buffer:
                    if res.name == "Vertex Buffer":
                        expectedUsage += [(iaSetVertexBuffers[0],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.VertexBuffer) for eid in drawEIDs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name == "Unused Vertex Buffer":
                        expectedUsage += [(iaSetVertexBuffers[0],rd.ResourceUsage.Bind)]
                        expectedUsage += [(iaSetVertexBuffers[1],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(iaSetVertexBuffers[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name == "Index Buffer":
                        expectedUsage += [(iaSetIndexBuffers[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.IndexBuffer) for eid in indexedEIDs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name == "Unused Index Buffer":
                        expectedUsage += [(iaSetIndexBuffers[0],rd.ResourceUsage.Bind)]
                        expectedUsage += [(iaSetIndexBuffers[1],rd.ResourceUsage.UnBind)]
                    elif res.name == "VS SRV Buffer":
                        expectedUsage += [(eid,rd.ResourceUsage.VS_Resource) for eid in drawEIDs]
                    elif res.name == "VS UAV Buffer":
                        expectedUsage += [(eid,rd.ResourceUsage.VS_RWResource) for eid in drawEIDs]
                    elif res.name == "PS UAV Buffer":
                        expectedUsage += [(eid,rd.ResourceUsage.PS_RWResource) for eid in drawEIDs]
                    elif res.name == "VS CBV":
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in vsSetConstantBuffers]
                        expectedUsage += [(eid,rd.ResourceUsage.VS_Constants) for eid in drawEIDs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name == "PS CBV":
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in psSetConstantBuffers]
                        expectedUsage += [(eid,rd.ResourceUsage.PS_Constants) for eid in drawEIDs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name == "PS Unused CBV":
                        expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in psSetConstantBuffers]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name == "CS UAV Buffer":
                        expectedUsage += [(eid,rd.ResourceUsage.CS_RWResource) for eid in dispatchEIDs]
                    elif res.name == "CS CBV":
                        for i in range(0, len(csSetConstantBuffers)-1):
                            expectedUsage += [(csSetConstantBuffers[i],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.CS_Constants) for eid in dispatchEIDs]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                    elif res.name == "CS Unused CBV":
                        for i in range(0, len(csSetConstantBuffers)-1):
                            expectedUsage += [(csSetConstantBuffers[i],rd.ResourceUsage.Bind)]
                        expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                        expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                        expectedUsage += [(csSetConstantBuffers[-1],rd.ResourceUsage.UnBind)]
                        expectedUsage += [(csSetConstantBuffers[-1],rd.ResourceUsage.Bind)]
                    elif res.name == "Indirect Buffer":
                        expectedUsage += [(eid,rd.ResourceUsage.Indirect) for eid in indirectEIDs]
                elif res.type == rd.ResourceType.Sampler:
                    expectedUsage += [(eid,rd.ResourceUsage.Bind) for eid in psSetSamplers]
                    expectedUsage += [(eid,rd.ResourceUsage.Sampler) for eid in drawEIDs]
                    expectedUsage += [(swapDeviceContextStates[0],rd.ResourceUsage.UnBind)]
                    expectedUsage += [(swapDeviceContextStates[1],rd.ResourceUsage.Bind)]
                    expectedUsage += [(eid,rd.ResourceUsage.UnBind) for eid in clearStates]
                elif res.type == rd.ResourceType.Texture:
                    if res.name == "Smiley Texture":
                        expectedUsage += [(eid,rd.ResourceUsage.PS_Resource) for eid in drawEIDs]
                        expectedUsage += [(eid,rd.ResourceUsage.CS_Resource) for eid in dispatchEIDs]
                else:
                    raise rdtest.TestFailureException(f"'{res.name}' {res.resourceId} Unexpected resource type {res.type.name}")
                expectedUsage.sort(key=lambda x: x[0])
                self.check_resource_usage(res, expectedUsage)