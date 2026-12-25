#include "wsi_edid.h"

namespace dxvk::wsi {

  std::optional<WsiDisplayMetadata> parseColorimetryInfo(
    const WsiEdidData&        edidData) {
    // Android SDL2 WSI has no EDID; report no static colorimetry/HDR metadata.
    (void)edidData;
    return std::nullopt;
  }

}
