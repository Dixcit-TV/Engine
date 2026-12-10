#include "RHIInterface.h"
#include <cassert>
#include "../App/Viewport.h"

#include "DX12RHI/DX12RHI.h"

std::unique_ptr<RHIInterface> RHIInterface::Create(RHIType inType, const Viewport& inViewport, void* inWindowHandle)
{
    assert(!bHasInstance && "Cannot create more than one RHIInterface.");
    switch (inType)
    {
    case RHIType::DX12:
        return std::make_unique<DX12RHI>(inViewport, inWindowHandle);
    default:
        assert(false);
        return nullptr;
    }
}