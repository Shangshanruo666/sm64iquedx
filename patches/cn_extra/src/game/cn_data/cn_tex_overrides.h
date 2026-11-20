// Geometry for the iQue power-meter overlay. Texture pixels are loaded at
// runtime by cn_rom_assets.c.

#ifndef CN_TEX_OVERRIDES_H
#define CN_TEX_OVERRIDES_H

#include "types.h"

// `vertex_power_meter_health_segments` is the four-vertex gauge quad. The US
// ROM straddles the widget origin (y = -16..+16); iQue moves it lower with the
// redrawn artwork.
// cell -- 「能量」 is a 16px glyph where "POWER" was 8px, so the whole picture was
// nudged down to keep the label clear of the cloud.
//
// Overlaying the pixels without overlaying these vertices leaves the gauge
// sitting four texels high in its socket: the cloud's dark rim shows all the way
// round the sphere and the widget reads as two rings stacked on top of each
// other. The artwork and the geometry that consumes it are one unit -- moving
// one without the other is the bug.
//
// Only ob[1] differs between the two roms; the other 15 bytes of every vertex
// are identical, which the generator asserts.
static const s16 sCnPowMeterGaugeY_us[4] = { -16, -16, 16, 16 };
static const s16 sCnPowMeterGaugeY_cn[4] = { -20, -20, 12, 12 };

#define CN_POW_METER_GAUGE_VTX_COUNT 4

#endif // CN_TEX_OVERRIDES_H
