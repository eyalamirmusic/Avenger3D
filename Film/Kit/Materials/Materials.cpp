#include "Film/Kit/Materials/Materials.h"

namespace Avenger::Materials
{
Material scaled(Material material, float times)
{
    auto enlarge = [times](TextureSlot& slot)
    { slot.transform.scale = slot.transform.scale / times; };

    enlarge(material.baseColourTexture);
    enlarge(material.metallicRoughnessTexture);
    enlarge(material.normalTexture);
    enlarge(material.occlusionTexture);

    if (material.clearcoat)
    {
        enlarge(material.clearcoat->roughnessTexture);
        enlarge(material.clearcoat->normalTexture);
    }

    if (material.anisotropy)
        enlarge(material.anisotropy->texture);

    return material;
}
} // namespace Avenger::Materials
