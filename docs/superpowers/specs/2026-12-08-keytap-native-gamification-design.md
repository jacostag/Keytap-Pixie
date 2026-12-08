# Keytap Plasma 6 Native Gamification & Seasonal Customization Design

## Intent
Bring unlockable characters, desktops, outfits, color swatches, everyday desk accessories, and seasonal holiday clothes/accessories directly into the native Qt6/Kirigami `local/keytap-plasma6` application so users can customize their live floating desktop widget without relying on the web studio.

## Approach
- **Chosen**: Procedural C++ `QQuickImageProvider` (`SpriteSheetProvider`) rendering a 256×256 4×4 sprite sheet (`QImage`, 64×64 cells scaled 2× from a 32×32 pixel grid) on demand at `image://keytap/sheet?<revision>`.
- **Rejected**: Pre-baked PNG sheets (combinatorial explosion across characters, desktops, outfits, colors, and toggleable props).

## Catalog
- **Characters (5)**: `office_worker` (0), `headphone_dev` (150), `desk_cat` (400), `cozy_bot` (900), `pixel_wizard` (1,800).
- **Desktops (6)**: `warm_oak` (0), `dark_walnut` (100), `frosted_glass` (350), `rgb_cyber` (700), `sakura_wood` (1,100), `winter_frost` (1,500 or December).
- **Outfits (8)**: `slate` (0), `cardigan` (150), `hoodie` (500), `breeze` (1,200), `cyber_neon` (1,600), `cozy_flannel` (800), plus holiday outfits `holiday_sweater` (Dec or 600) and `spooky_cloak` (Oct or 600).
- **Color Swatches (12)**: Default + 11 curated accent/outfit colors that override the outfit primary color (auto-computing shadow tone).
- **Accessories (14)**:
  - Everyday (9): `coffee_mug` (0), `succulent` (50), `mech_keyboard` (200), `headphones_stand` (300), `desk_lamp` (450), `rubber_duck` (600), `pomodoro_clock` (800), `rgb_strip` (1,000), `dual_monitor` (1,500).
  - Holiday (5): `santa_set` (Dec or 300), `witch_set` (Oct or 300), `party_set` (Jan or 300), `valentine_set` (Feb or 300), `summer_set` (Jul/Aug or 300).

## Unlock & Persistence Rules
- Items unlock when `totalKeystrokes >= minTotalKeys`, OR `previewAllUnlocks == true`, OR the item's `holidayMonth` matches the current calendar month.
- All selections persist in `~/.config/keytaprc` under `[Customization]`.
