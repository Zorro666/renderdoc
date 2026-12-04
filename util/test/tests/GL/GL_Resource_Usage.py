from typing import List, Tuple

import renderdoc as rd
import rdtest

class GL_Resource_Usage(rdtest.Resource_Usage):
    internal = False
    demos_test_name = 'GL_Resource_Usage'

    def check_capture(self):
        super(GL_Resource_Usage, self).check_capture()

        # Walk the actions finding all the Dispatch, Draw, DrawIndexed, DrawIndirect, DrawIndirectCount
        drawEIDs: List[int] = []
        indexedEIDs: List[int] = []
        dispatchEIDs: List[int] = []
        indirectEIDs: List[int] = []
        submitEIDs: List[int] = []
        clearEIDs: List[int] = []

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
            if flags & rd.ActionFlags.Clear:
                clearEIDs.append(action.eventId)
            for e in action.events:
                if e.eventId > self.markerEnd:
                    continue
                eventName = self.sdfile.chunks[e.chunkIndex].name

        drawEIDs = self.prune_and_sort(drawEIDs)
        indexedEIDs = self.prune_and_sort(indexedEIDs)
        dispatchEIDs = self.prune_and_sort(dispatchEIDs)
        indirectEIDs = self.prune_and_sort(indirectEIDs)
        submitEIDs = self.prune_and_sort(submitEIDs)
        clearEIDs = self.prune_and_sort(clearEIDs)

        action = self.find_action("Draw")
        self.set_event(action.eventId+1, False)
        defaultVS = self.controller.GetPipelineState().GetShader(rd.ShaderStage.Vertex)
        defaultFS = self.controller.GetPipelineState().GetShader(rd.ShaderStage.Pixel)

        action = self.find_action("Dispatch")
        self.set_event(action.eventId+1, False)
        defaultCS = self.controller.GetPipelineState().GetShader(rd.ShaderStage.Compute)

        with rdtest.log.auto_section("Checking Resource Usage"):
            for res in self.resources:
                expectedUsage: List[Tuple[int,rd.ResourceUsage]] = []
                if res.type == rd.ResourceType.DescriptorStore:
                    expectedUsage = []
                elif res.type == rd.ResourceType.StateObject:
                    if res.name == "Default Program":
                        expectedUsage = [(eid, rd.ResourceUsage.VS_Shader) for eid in drawEIDs]
                        expectedUsage += [(eid, rd.ResourceUsage.PS_Shader) for eid in drawEIDs]
                    elif res.name == "CS Program":
                        expectedUsage = [(eid, rd.ResourceUsage.CS_Shader) for eid in dispatchEIDs]
                    else:
                        expectedUsage = []
                elif res.type == rd.ResourceType.Buffer:
                    if res.name == "Vertex Buffer":
                        expectedUsage = [(eid, rd.ResourceUsage.VertexBuffer) for eid in drawEIDs]
                    elif res.name == "Index Buffer":
                        expectedUsage = [(eid, rd.ResourceUsage.IndexBuffer) for eid in indexedEIDs]
                    elif res.name == "Indirect Buffer":
                        expectedUsage = [(eid, rd.ResourceUsage.Indirect) for eid in indirectEIDs]
                    elif res.name == "VS UsedUAV Buffer":
                        expectedUsage = [(eid, rd.ResourceUsage.VS_RWResource) for eid in drawEIDs]
                    elif res.name == "FS UsedUAV Buffer":
                        expectedUsage = [(eid, rd.ResourceUsage.PS_RWResource) for eid in drawEIDs]
                    elif res.name == "CS UsedUAV Buffer":
                        expectedUsage = [(eid, rd.ResourceUsage.CS_RWResource) for eid in dispatchEIDs]
                    elif res.name == "UsedCBV Buffer":
                        expectedUsage = [(eid, rd.ResourceUsage.VS_Constants) for eid in drawEIDs]
                        expectedUsage += [(eid, rd.ResourceUsage.PS_Constants) for eid in drawEIDs]
                        expectedUsage += [(eid, rd.ResourceUsage.CS_Constants) for eid in dispatchEIDs]
                    else:
                        expectedUsage = []
                elif res.type == rd.ResourceType.Shader:
                    if res.resourceId == defaultVS:
                        expectedUsage += [(eid, rd.ResourceUsage.VS_Shader) for eid in drawEIDs]
                    elif res.resourceId == defaultFS:
                        expectedUsage += [(eid, rd.ResourceUsage.PS_Shader) for eid in drawEIDs]
                    elif res.resourceId == defaultCS:
                        expectedUsage += [(eid, rd.ResourceUsage.CS_Shader) for eid in dispatchEIDs]
                    else:
                        expectedUsage = []
                elif res.type == rd.ResourceType.Texture:
                    if res.name == "UsedSRV Texture":
                        expectedUsage = [(eid, rd.ResourceUsage.VS_Resource) for eid in drawEIDs]
                        expectedUsage += [(eid, rd.ResourceUsage.PS_Resource) for eid in drawEIDs]
                        expectedUsage += [(eid, rd.ResourceUsage.CS_Resource) for eid in dispatchEIDs]
                    else:
                        expectedUsage = []
                elif res.type == rd.ResourceType.Device:
                    expectedUsage = []
                elif res.type == rd.ResourceType.SwapchainImage:
                    if res.name == "Backbuffer Color":
                        expectedUsage = [(eid, rd.ResourceUsage.Clear) for eid in clearEIDs]
                        expectedUsage += [(eid, rd.ResourceUsage.ColorTarget) for eid in drawEIDs]
                    elif res.name == "Backbuffer Depth":
                        expectedUsage += [(eid, rd.ResourceUsage.DepthStencilTarget) for eid in drawEIDs]
                    else:
                        expectedUsage = []
                else:
                    raise rdtest.TestFailureException(f"'{res.name}' {res.resourceId} Unexpected resource type {res.type.name}")
                expectedUsage.sort(key=lambda x: x[0])
                self.check_resource_usage(res, expectedUsage)