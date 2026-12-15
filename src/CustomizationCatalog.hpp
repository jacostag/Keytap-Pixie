#pragma once

#include <QDate>
#include <QString>
#include <vector>

namespace keytap {

struct OutfitPalette {
  const char* shirt;
  const char* shirtShadow;
  const char* collar;
  const char* hair;
  const char* hairHighlight;
  const char* skin;
  const char* skinShadow;
  const char* chair;
};

struct CharacterDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  const char* badgeColor;
};

struct OutfitDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  int holidayMonth; // 0 = non-holiday, 1..12 = auto-unlocked during month
  const char* holidayLabel;
  OutfitPalette palette;
};

struct DesktopDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  int holidayMonth;
  const char* holidayLabel;
  const char* topColor;
  const char* lipColor;
  const char* apronColor;
  const char* legColor;
  const char* accentColor;
};

struct AccessoryDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  int holidayMonth1;
  int holidayMonth2;
  const char* holidayLabel;
  const char* previewColor;
};

struct MascotDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  const char* previewColor;
};

struct BackgroundDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  const char* previewColor;
  const char* accentColor;
};

struct WallClockDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  const char* previewColor;
  const char* accentColor;
};

struct RoomSurfaceDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  const char* primaryColor;
  const char* secondaryColor;
};

struct AchievementDef {
  const char* id;
  const char* title;
  const char* description;
  const char* requirementLabel;
  const char* badgeColor;
};

struct MonitorDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  const char* bezelColor;
  const char* standColor;
};

struct ScreenAnimDef {
  const char* id;
  const char* name;
  const char* description;
  quint64 minTotalKeys;
  const char* previewColor;
};

struct ThemePackDef {
  const char* id;
  const char* name;
  const char* themeBadge;
  const char* description;
  quint64 minTotalKeys;
  int holidayMonth;
  const char* accentColor;
  const char* characterId;
  const char* outfitId;
  const char* desktopId;
  const char* mascotId;
  const char* backgroundId;
  const char* monitorId;
  const char* screenAnimId;
  const char* accessoryId;
  const char* wallClockId;
  const char* wallId;
  const char* floorId;
};

struct ColorSwatchDef {
  const char* id;
  const char* name;
  const char* hex; // empty = outfit default
};

inline bool isHolidayMonthActive(int m1, int m2 = 0) {
  if (m1 <= 0 && m2 <= 0) {
    return false;
  }
  const int cur = QDate::currentDate().month();
  return cur == m1 || (m2 > 0 && cur == m2);
}

inline const std::vector<CharacterDef>& allCharacters() {
  static const std::vector<CharacterDef> kList = {
    {"office_worker", "Office Worker", "Classic minimalist typist at the desk.", 0, "#4A6278"},
    {"headphone_dev", "Headphone Dev", "Studio over-ear headphones & focused visor.", 150, "#3DAEE9"},
    {"shiba_dev", "Shiba Inu Coder", "Cheerful golden Shiba pup tapping at the desk.", 250, "#F59E0B"},
    {"desk_cat", "Desk Cat", "Pixel tabby cat tapping paws on the keys.", 400, "#E67E22"},
    {"pixel_ninja", "Midnight Ninja", "Stealthy shinobi with flowing crimson headband.", 650, "#EF4444"},
    {"cozy_bot", "Cozy Bot", "Friendly CRT desktop robot with glowing eyes.", 900, "#1ABC9C"},
    {"astronaut", "Space Astronaut", "Orbiting explorer with reflective gold visor.", 1100, "#F8FAFC"},
    {"cozy_frog", "Desk Frog", "Chill emerald frog with big eyes & rosy cheeks.", 1400, "#22C55E"},
    {"pixel_knight", "Pixel Knight", "Valiant steel-helmed knight with crimson plume.", 1600, "#94A3B8"},
    {"pixel_wizard", "Pixel Wizard", "Pointed hat & glowing rune keyboard sparks.", 1800, "#8E44AD"},
    {"cyber_fox", "Cyber Fox", "Sleek crimson fox with glowing cyan cyber visor.", 2200, "#F97316"},
    {"cozy_panda", "Cozy Panda", "Chill giant panda with round ears & calm focus.", 2600, "#E2E8F0"},
    // Special Pack Characters
    {"pixel_hero", "Caped Vigilante", "Superhero Pack — masked hero ready for action.", 300, "#DC2626"},
    {"elf_mage", "High Elf Archmage", "Fantasy Pack — silver-haired elf with gold circlet.", 300, "#10B981"},
    {"pixel_vampire", "Count Pixel", "Halloween Pack — classic vampire with red eyes & fangs.", 300, "#991B1B"},
    {"pixel_skeleton", "Spooky Skeleton", "Halloween Pack — rattling pixel skull with glowing eyes.", 300, "#E2E8F0"},
    {"pixel_pirate", "Captain Pixel", "Pirate Pack — tricorne hat with skull emblem, eye patch & gold earring.", 300, "#D97706"},
    {"neon_rider", "Neon Visor Rider", "Synthwave Pack — 80s swept hair & glowing magenta/cyan synth visor.", 300, "#EC4899"},
  };
  return kList;
}

inline const std::vector<OutfitDef>& allOutfits() {
  static const std::vector<OutfitDef> kList = {
    {
      "slate", "Classic Slate Shirt", "Crisp minimalist button-down.", 0, 0, "",
      {"#4A6278", "#344758", "#E2E8F0", "#252B33", "#3B4452", "#F0C8A8", "#D7A885", "#2C333D"}
    },
    {
      "cardigan", "Cream Knit Cardigan", "Warm knitwear for morning focus.", 150, 0, "",
      {"#D8CFC0", "#B5AA97", "#5B6C7D", "#4A372B", "#694F3E", "#EBC09D", "#CFA07C", "#3A342F"}
    },
    {
      "denim_jacket", "Vintage Denim Jacket", "Classic indigo denim with brass buttons.", 300, 0, "",
      {"#2B5B84", "#1D3F5E", "#E2E8F0", "#2B3038", "#47515E", "#F0C8A8", "#D7A885", "#28313B"}
    },
    {
      "hoodie", "Charcoal Studio Hoodie", "Low-key monochrome evening hoodie.", 500, 0, "",
      {"#323842", "#20242B", "#64748B", "#1B2028", "#353F4E", "#F2CCA8", "#D9AE88", "#222730"}
    },
    {
      "lab_coat", "Scientist Lab Coat", "Crisp white lab coat over teal shirt.", 600, 0, "",
      {"#F1F5F9", "#CBD5E1", "#0D9488", "#334155", "#64748B", "#F0C8A8", "#D7A885", "#334155"}
    },
    {
      "cozy_flannel", "Autumn Flannel", "Warm crimson-rust studio shirt.", 800, 0, "",
      {"#A93226", "#78281F", "#F5CBA7", "#3E2723", "#5D4037", "#F0C8A8", "#D7A885", "#3B2F2F"}
    },
    {
      "varsity_jacket", "Retro Varsity Jacket", "Burgundy jacket with cream sleeves.", 950, 0, "",
      {"#881337", "#4C0519", "#FEF3C7", "#1F2937", "#374151", "#F0C8A8", "#D7A885", "#292524"}
    },
    {
      "breeze", "Breeze Blue Blazer", "Signature KDE Breeze tailored jacket.", 1200, 0, "",
      {"#2980B9", "#1D5E8A", "#F8FAFC", "#2B3038", "#47515E", "#ECC3A2", "#D2A481", "#28313B"}
    },
    {
      "kimono_haori", "Indigo Studio Haori", "Traditional indigo haori with gold cord.", 1350, 0, "",
      {"#1E3A8A", "#172554", "#FACC15", "#18181B", "#3F3F46", "#F0C8A8", "#D7A885", "#1E293B"}
    },
    {
      "cyber_neon", "Cyber Neon Jacket", "Synthwave dark jacket with cyan trim.", 1600, 0, "",
      {"#1E1B4B", "#110F2E", "#22D3EE", "#0F172A", "#6366F1", "#F0C8A8", "#D7A885", "#1E293B"}
    },
    {
      "tuxedo", "Midnight Tuxedo", "Formal black tuxedo with crisp bow tie.", 2000, 0, "",
      {"#111827", "#030712", "#F8FAFC", "#1F2937", "#4B5563", "#F0C8A8", "#D7A885", "#1F2937"}
    },
    // Unique Signature Character Outfits
    {
      "dev_bomber", "Studio Bomber (Dev)", "Signature Headphone Dev techwear bomber.", 150, 0, "",
      {"#334155", "#1E293B", "#38BDF8", "#1E293B", "#475569", "#F0C8A8", "#D7A885", "#1E293B"}
    },
    {
      "shiba_bandana", "Shiba Bandana Hoodie", "Signature Shiba Inu hoodie with red bandana.", 250, 0, "",
      {"#EA580C", "#9A3412", "#DC2626", "#F59E0B", "#FBBF24", "#FEF3C7", "#FDE68A", "#451A03"}
    },
    {
      "cat_bell_sweater", "Cat Bell Knit", "Signature Desk Cat mint sweater with gold bell.", 400, 0, "",
      {"#2DD4BF", "#0F766E", "#FACC15", "#E67E22", "#F59E0B", "#FDEBD0", "#F5CBA7", "#134E4A"}
    },
    {
      "shinobi_gi", "Shinobi Battle Gi", "Signature Ninja dark tunic with crimson sash.", 650, 0, "",
      {"#18181B", "#09090B", "#DC2626", "#18181B", "#3F3F46", "#F0C8A8", "#D7A885", "#27272A"}
    },
    {
      "mech_chassis", "Titanium Mech Plating", "Signature Cozy Bot chestplate with cyan core.", 900, 0, "",
      {"#94A3B8", "#475569", "#22D3EE", "#64748B", "#CBD5E1", "#CBD5E1", "#94A3B8", "#334155"}
    },
    {
      "eva_spacesuit", "EVA Mission Suit", "Signature Astronaut white suit with chest pack.", 1100, 0, "",
      {"#F8FAFC", "#CBD5E1", "#3B82F6", "#F8FAFC", "#FFFFFF", "#F0C8A8", "#D7A885", "#475569"}
    },
    {
      "frog_overalls", "Garden Overalls", "Signature Desk Frog denim overalls & sunny tee.", 1400, 0, "",
      {"#2563EB", "#1D4ED8", "#FACC15", "#22C55E", "#4ADE80", "#BBF7D0", "#86EFAC", "#1E3A8A"}
    },
    {
      "plate_armor", "Silver Plate Armor", "Signature Knight steel cuirass with gold crest.", 1600, 0, "",
      {"#CBD5E1", "#64748B", "#FACC15", "#94A3B8", "#F1F5F9", "#F0C8A8", "#D7A885", "#334155"}
    },
    {
      "arcane_robe", "Starlit Arcane Robe", "Signature Wizard indigo robe with gold runes.", 1800, 0, "",
      {"#4C1D95", "#2E1065", "#FACC15", "#E2E8F0", "#FFFFFF", "#F0C8A8", "#D7A885", "#3B0764"}
    },
    {
      "cyber_trench", "Neon Street Trench", "Signature Cyber Fox trench with glowing trim.", 2200, 0, "",
      {"#1E293B", "#0F172A", "#06B6D4", "#DC2626", "#F97316", "#F8FAFC", "#CBD5E1", "#0F172A"}
    },
    {
      "bamboo_vest", "Bamboo Kung-Fu Vest", "Signature Panda jade & gold martial vest.", 2600, 0, "",
      {"#16A34A", "#14532D", "#FACC15", "#18181B", "#3F3F46", "#F8FAFC", "#CBD5E1", "#14532D"}
    },
    // Special Pack Outfits
    {
      "hero_suit", "Crimson & Gold Hero Suit", "Superhero Pack — armored suit with golden emblem & cape.", 300, 0, "",
      {"#1D4ED8", "#1E3A8A", "#FACC15", "#18181B", "#3F3F46", "#F0C8A8", "#D7A885", "#DC2626"}
    },
    {
      "elven_tunic", "Emerald Ranger Tunic", "Fantasy Pack — forest tunic with gold filigree.", 300, 0, "",
      {"#047857", "#064E3B", "#FACC15", "#E2E8F0", "#FFFFFF", "#F8E2CC", "#DFC3A6", "#3E2723"}
    },
    {
      "vampire_cape", "Count's Velvet Cape", "Halloween Pack — obsidian waistcoat & crimson Dracula collar.", 300, 10, "Halloween (Oct)",
      {"#18181B", "#09090B", "#DC2626", "#09090B", "#27272A", "#E2E8F0", "#CBD5E1", "#7F1D1D"}
    },
    {
      "pirate_coat", "Captain's Sea Coat", "Pirate Pack — crimson & navy captain's coat with gold trim & sash.", 300, 0, "",
      {"#991B1B", "#7F1D1D", "#FACC15", "#1E293B", "#334155", "#EBC09D", "#CFA07C", "#1E3A5F"}
    },
    {
      "orbital_flightsuit", "Orbital Commander Suit", "Space Station Pack — white & cobalt flight suit with mission patch.", 300, 0, "",
      {"#E2E8F0", "#94A3B8", "#0EA5E9", "#F8FAFC", "#FFFFFF", "#F0C8A8", "#D7A885", "#1E3A8A"}
    },
    {
      "synthwave_bomber", "Outrun Neon Bomber", "Synthwave Pack — midnight satin jacket with hot-pink lapels & cyan trim.", 300, 0, "",
      {"#1E1B4B", "#0F0D2E", "#EC4899", "#18181B", "#3F3F46", "#F0C8A8", "#D7A885", "#22D3EE"}
    },
    // Seasonal Holiday Outfits
    {
      "newyear_sparkle", "New Year Gold Blazer", "Midnight blazer with gold celebration lapels.", 500, 1, "New Year (Jan)",
      {"#0F172A", "#020617", "#FACC15", "#1E293B", "#475569", "#F0C8A8", "#D7A885", "#1E293B"}
    },
    {
      "valentine_cardigan", "Valentine Heart Knit", "Soft rose-pink knit with pixel heart.", 500, 2, "Valentine's (Feb)",
      {"#EC4899", "#BE185D", "#FCE7F3", "#3F2727", "#6B4242", "#F2CCA8", "#D9AE88", "#4A2033"}
    },
    {
      "lunar_silk", "Lunar New Year Silk Tunic", "Festive crimson silk tunic with gold frog-knot trim.", 500, 2, "Lunar New Year (Feb)",
      {"#B91C1C", "#7F1D1D", "#FACC15", "#18181B", "#3F3F46", "#F0C8A8", "#D7A885", "#450A0A"}
    },
    {
      "stpatricks_vest", "Shamrock Emerald Vest", "Festive emerald vest with gold trim.", 500, 3, "St. Patrick's (Mar)",
      {"#15803D", "#14532D", "#FACC15", "#7C2D12", "#B45309", "#F0C8A8", "#D7A885", "#1E3A2F"}
    },
    {
      "summer_hawaiian", "Tropical Aloha Shirt", "Vibrant turquoise shirt with pixel flowers.", 500, 7, "Summer (Jul)",
      {"#06B6D4", "#0E7490", "#FEF08A", "#2B3038", "#47515E", "#EBC09D", "#CFA07C", "#164E63"}
    },
    {
      "spooky_cloak", "Spooky Midnight Cloak", "Deep purple & pumpkin-trimmed cloak.", 600, 10, "Halloween (Oct)",
      {"#4A235A", "#2E1437", "#F39C12", "#1C1C24", "#3E3E50", "#EAD7C3", "#CBB39B", "#261C2C"}
    },
    {
      "holiday_sweater", "Festive Holiday Sweater", "Cozy red & gold winter knit sweater.", 600, 12, "Christmas (Dec)",
      {"#C0392B", "#922B21", "#F1C40F", "#2C221E", "#4A3B32", "#F0C8A8", "#D7A885", "#1E4D2B"}
    },
  };
  return kList;
}

inline const std::vector<DesktopDef>& allDesktops() {
  static const std::vector<DesktopDef> kList = {
    {"warm_oak", "Warm Oak", "Classic minimalist natural wood desk.", 0, 0, "", "#8C6D53", "#A68568", "#5C4534", "#3B4252", "#A68568"},
    {"dark_walnut", "Dark Walnut", "Rich espresso hardwood studio desk.", 100, 0, "", "#4E3629", "#694A39", "#332219", "#1F242D", "#694A39"},
    {"standing_steel", "Standing Steel", "Brushed aluminum standing workstation.", 250, 0, "", "#94A3B8", "#CBD5E1", "#64748B", "#334155", "#E2E8F0"},
    {"frosted_glass", "Frosted Glass", "Sleek translucent slate-blue glass top.", 350, 0, "", "#64748B", "#94A3B8", "#475569", "#CBD5E1", "#38BDF8"},
    {"marble_white", "Carrara Marble", "Polished white marble top with gold legs.", 500, 0, "", "#E2E8F0", "#F8FAFC", "#CBD5E1", "#D4AF37", "#F1F5F9"},
    {"bamboo_zen", "Bamboo Zen", "Light eco bamboo desk with calm grain.", 650, 0, "", "#C8A96A", "#DFC48C", "#9A7E48", "#4A5568", "#84CC16"},
    {"rgb_cyber", "RGB Cyber Desk", "Carbon black battlestation with neon trim.", 700, 0, "", "#1E293B", "#38BDF8", "#0F172A", "#111827", "#A855F7"},
    {"copper_industrial", "Copper Industrial", "Hammered warm copper top with riveted iron legs.", 800, 0, "", "#B86B43", "#D98A5C", "#7C3F23", "#27272A", "#F59E0B"},
    {"retro_teak", "Vintage Teak", "Mid-century warm amber teak desk.", 950, 0, "", "#B45309", "#D97706", "#78350F", "#451A03", "#F59E0B"},
    {"sakura_wood", "Sakura Birch", "Soft blush-tinted birch wood desk.", 1100, 0, "", "#D4A5A5", "#F2C6C6", "#9E7676", "#6B5B5B", "#F472B6"},
    {"winter_frost", "Winter Frost Desk", "Icy snow-dusted cedar desk.", 1500, 12, "Christmas (Dec)", "#93C5FD", "#EFF6FF", "#60A5FA", "#334155", "#E0F2FE"},
    // Special Pack Desktops
    {"hero_command", "Hero Command Console", "Superhero Pack — titanium tactical desk with energy strips.", 300, 0, "", "#334155", "#38BDF8", "#1E293B", "#0F172A", "#FACC15"},
    {"enchanted_oak", "Enchanted Rune Desk", "Fantasy Pack — carved ancient wood glowing with runes.", 300, 0, "", "#5C4033", "#855830", "#3E2723", "#2D1B12", "#38BDF8"},
    {"haunted_coffin", "Haunted Manor Desk", "Halloween Pack — gothic ebony desk with cobwebs.", 300, 10, "Halloween (Oct)", "#1C1917", "#44403C", "#0C0A09", "#292524", "#A855F7"},
    {"ship_quarterdeck", "Ship's Quarterdeck", "Pirate Pack — weathered oak ship desk with brass corner brackets.", 300, 0, "", "#784421", "#9A5B2C", "#4A2711", "#2B180B", "#F59E0B"},
    {"orbital_console", "Orbital Command Console", "Space Station Pack — brushed titanium deck with glowing telemetry strips.", 300, 0, "", "#64748B", "#94A3B8", "#334155", "#1E293B", "#38BDF8"},
    {"outrun_desk", "Outrun Neon Desk", "Synthwave Pack — glossy dark synth desk with pulsing magenta/cyan edge.", 300, 0, "", "#1E1B4B", "#EC4899", "#0F0D2E", "#09071A", "#22D3EE"},
  };
  return kList;
}

inline const std::vector<AccessoryDef>& allAccessories() {
  static const std::vector<AccessoryDef> kList = {
    // Everyday props
    {"coffee_mug", "Steaming Coffee Mug", "Warm ceramic mug with pixel steam.", 0, 0, 0, "", "#6F4E37"},
    {"succulent", "Potted Succulent", "Compact terracotta desk plant.", 50, 0, 0, "", "#38A169"},
    {"smartphone", "Desk Smartphone", "Angled phone stand with live notification glow.", 100, 0, 0, "", "#38BDF8"},
    {"studio_mic", "Boom Studio Mic", "Articulated podcast mic with live red LED.", 150, 0, 0, "", "#EF4444"},
    {"mech_keyboard", "Mechanical Keyboard", "Dark chassis board with Breeze ESC key.", 200, 0, 0, "", "#3DAEE9"},
    {"snack_bowl", "Desk Snack Bowl", "Tiny ceramic bowl of focus snacks.", 250, 0, 0, "", "#F59E0B"},
    {"headphones_stand", "Headphone Stand", "Minimalist desk stand with studio cans.", 300, 0, 0, "", "#64748B"},
    {"desk_mat", "Stitched Desk Mat", "Wide dark felt pad under keyboard & mouse.", 350, 0, 0, "", "#1E293B"},
    {"mini_globe", "Spinning Desk Globe", "Brass-mounted pixel Earth globe spinning gently.", 400, 0, 0, "", "#0EA5E9"},
    {"desk_lamp", "Warm Architect Lamp", "Cantilevered lamp casting amber glow.", 450, 0, 0, "", "#FBBF24"},
    {"rubber_duck", "Rubber Duck", "Classic yellow debugging companion.", 600, 0, 0, "", "#FACC15"},
    {"pomodoro_clock", "Mini Desk Timer", "Compact focus timer on the right edge.", 800, 0, 0, "", "#DA4453"},
    {"rgb_strip", "Under-Desk RGB Strip", "Animated ambient LED underglow.", 1000, 0, 0, "", "#A855F7"},
    {"dual_monitor", "Vertical Monitor", "Secondary vertical display for logs.", 1500, 0, 0, "", "#0EA5E9"},
    {"desk_printer", "Desk Inkjet Printer", "Compact office printer feeding out a fresh page.", 550, 0, 0, "", "#94A3B8"},
    // Special Pack Accessories
    {"hero_beacon", "Hero Signal Beacon", "Superhero Pack — glowing mini sky-signal lamp.", 300, 0, 0, "", "#FACC15"},
    {"crystal_ball", "Glowing Crystal Ball", "Fantasy Pack — swirling arcane orb on brass stand.", 300, 0, 0, "", "#A855F7"},
    {"bubbling_cauldron", "Bubbling Cauldron", "Halloween Pack — cast-iron pot with glowing green brew.", 300, 10, 0, "Halloween (Oct)", "#22C55E"},
    {"treasure_chest", "Treasure Chest", "Pirate Pack — open oak chest overflowing with sparkling gold doubloons.", 300, 0, 0, "", "#F59E0B"},
    {"holo_planet", "Hologram Planet", "Space Station Pack — hovering holographic ringed planet on desk emitter.", 300, 0, 0, "", "#38BDF8"},
    {"retro_boombox", "Cassette Boombox", "Synthwave Pack — classic silver 80s boombox with pulsing neon speakers.", 300, 0, 0, "", "#EC4899"},

    // Holiday hats & seasonal props
    {"santa_set", "Santa Hat & Mini Tree", "Festive Santa hat + tiny lit pine tree.", 300, 12, 0, "Christmas (Dec)", "#DC2626"},
    {"witch_set", "Witch Hat & Pumpkin", "Pointed witch hat + glowing jack-o'-lantern.", 300, 10, 0, "Halloween (Oct)", "#F97316"},
    {"party_set", "Party Hat & Confetti", "Celebration cone hat + floating confetti.", 300, 1, 0, "New Year (Jan)", "#F59E0B"},
    {"valentine_set", "Heart Mug & Rose", "Pink heart cup + desk rose vase.", 300, 2, 0, "Valentine's (Feb)", "#EC4899"},
    {"stpatricks_set", "Leprechaun Hat & Clover Pot", "Emerald buckled top hat + lucky shamrock desk pot.", 300, 3, 0, "St. Patrick's (Mar)", "#16A34A"},
    {"easter_set", "Bunny Ears & Basket", "Pastel bunny ears + colorful Easter egg basket.", 300, 4, 0, "Easter (Apr)", "#C084FC"},
    {"summer_set", "Shades & Iced Drink", "Cool pixel sunglasses + iced citrus drink.", 300, 7, 8, "Summer (Jul-Aug)", "#06B6D4"},
  };
  return kList;
}

inline const std::vector<MascotDef>& allMascots() {
  static const std::vector<MascotDef> kList = {
    {"none", "No Mascot", "Keep the desk & floor space clear.", 0, "#64748B"},
    {"floor_cat", "Tuxedo Desk Cat", "Tuxedo cat perched on top of the desk flicking its tail.", 50, "#334155"},
    {"calico_cat", "Calico Desk Cat", "Patched white, orange & black cat lounging on the desk.", 100, "#F97316"},
    {"orange_cat", "Orange Tabby Cat", "Chonky ginger cat loafing right on top of the desk.", 150, "#EA580C"},
    {"corgi_pup", "Cozy Corgi Pup", "Happy pixel corgi wagging beside the chair.", 200, "#E67E22"},
    {"pixel_hamster", "Hamster in Wheel", "Energetic golden hamster running in its wheel.", 250, "#FBBF24"},
    {"floor_bunny", "Fluffy Desk Bunny", "Soft white bunny with twitching long ears.", 300, "#F8FAFC"},
    {"baby_otter", "Playful Baby Otter", "Cozy river otter lounging with its favorite pebble.", 350, "#92400E"},
    {"mini_roomba", "Mini Roomba Bot", "Autonomous floor vacuum scooting back & forth.", 400, "#38BDF8"},
    {"fish_bowl", "Fish in Globe", "Round glass fishbowl on the desk with a swimming goldfish.", 450, "#38BDF8"},
    {"pixel_rat", "Cozy Pixel Rat", "Clever little floor rat twitching its whiskers & long tail.", 500, "#94A3B8"},
    {"pixel_penguin", "Waddling Penguin", "Cute tuxedo penguin flapping its flippers.", 550, "#0EA5E9"},
    {"pixel_snake", "Coiled Garden Snake", "Emerald pixel snake flicking its tiny red tongue on the floor.", 600, "#22C55E"},
    {"pixel_spider", "Dangling Desk Spider", "Friendly fuzzy pixel spider hanging on a silk thread under the desk.", 650, "#475569"},
    {"pixel_slime", "Bouncy Pixel Slime", "Translucent emerald slime hopping along the floor.", 700, "#22C55E"},
    {"red_panda", "Sleepy Red Panda", "Fluffy rust-red panda with striped tail.", 950, "#DC2626"},
    {"baby_dragon", "Tiny Pixel Dragon", "Sleepy violet hatchling puffing tiny sparks.", 1200, "#A855F7"},
    // Special Pack Mascots
    {"super_pup", "Caped Super Pup", "Superhero Pack — heroic pup in a fluttering red cape.", 300, "#DC2626"},
    {"mini_phoenix", "Ember Phoenix Chick", "Fantasy Pack — fiery baby phoenix with glowing wings.", 300, "#F97316"},
    {"spooky_ghost", "Friendly Pixel Ghost", "Halloween Pack — bobbing sheet ghost floating below.", 300, "#E2E8F0"},
    {"pixel_parrot", "Pixel Parrot", "Pirate Pack — scarlet, gold & cobalt macaw first mate.", 300, "#EF4444"},
    {"mini_rover", "Mini Mars Rover", "Space Station Pack — 6-wheeled solar Mars rover with blinking camera mast.", 300, "#38BDF8"},
    {"neon_cat", "Synthwave Neon Cat", "Synthwave Pack — sleek midnight cat with magenta shades perched on the desk.", 300, "#EC4899"},
  };
  return kList;
}

inline const std::vector<BackgroundDef>& allBackgrounds() {
  static const std::vector<BackgroundDef> kList = {
    {"none", "Minimal (Transparent)", "Clean transparent widget backdrop.", 0, "#334155", "#64748B"},
    {"live_window", "Live Day/Night Window", "Syncs sky to your local clock + weather.", 0, "#38BDF8", "#F59E0B"},
    {"city_window", "Night City Window", "Starry moonlit window with distant skyline.", 100, "#0F172A", "#38BDF8"},
    {"day_window", "Sunny Sky Window", "Bright blue sky with drifting pixel clouds.", 200, "#38BDF8", "#FDE047"},
    {"aquarium", "Glowing Pixel Aquarium", "Illuminated fish tank with swimming fish & bubbles.", 250, "#0284C7", "#F97316"},
    {"rainy_mountain", "Rainy Mountain Window", "Misty alpine peaks framed in wood with gentle rain.", 300, "#334155", "#38BDF8"},
    {"bookshelf", "Cozy Bookshelf", "Warm wooden shelves filled with colorful books.", 350, "#78350F", "#F59E0B"},
    {"fireplace", "Cozy Brick Fireplace", "Warm brick hearth with crackling pixel flames.", 450, "#991B1B", "#F97316"},
    {"string_lights", "Warm Fairy Lights", "Draped golden string lights glowing softly.", 500, "#1E293B", "#FBBF24"},
    {"arcade_cabinet", "Retro Arcade Cabinet", "Classic standing arcade with animated mini-screen.", 650, "#312E81", "#EC4899"},
    {"vinyl_corner", "Vinyl Record & Speaker", "Spinning turntable & pulsing hi-fi tower speaker.", 750, "#78350F", "#F59E0B"},
    {"plant_wall", "Indoor Plant Shelf", "Tiered wooden shelves with hanging vines & ferns.", 800, "#15803D", "#84CC16"},
    {"neon_studio", "Neon Accent Wall", "Acoustic studio panels with glowing LED strip.", 850, "#1E1B4B", "#EC4899"},
    {"printer_workbench", "3D Printer Workbench", "Sturdy workbench with a busy 3D printer layering a tiny print.", 600, "#334155", "#F97316"},
    // Special Pack Side Backgrounds
    {"hero_rooftop", "Hero Rooftop Signal", "Superhero Pack — dramatic night city with sky spotlight.", 300, "#0F172A", "#FACC15"},
    {"castle_tower", "Wizard Castle Arch", "Fantasy Pack — stone arch with floating magic lanterns.", 300, "#312E81", "#A855F7"},
    {"haunted_graveyard", "Blood Moon Window", "Halloween Pack — crimson moon, bats & haunted tree.", 300, "#450A0A", "#EF4444"},
    {"ship_porthole", "Ocean Porthole", "Pirate Pack — riveted brass porthole with rolling waves & distant sail.", 300, "#0369A1", "#F59E0B"},
    {"mars_porthole", "Mars Orbit Porthole", "Space Station Pack — steel airlock window overlooking Mars & stars.", 300, "#0F172A", "#EA580C"},
  };
  return kList;
}

inline const std::vector<WallClockDef>& allWallClocks() {
  static const std::vector<WallClockDef> kList = {
    {"none", "No Wall Clock", "Keep the wall space open.", 0, "#334155", "#64748B"},
    {"classic_round", "Classic Round Clock", "White analog dial with live clock hands.", 50, "#F8FAFC", "#1E293B"},
    {"digital_led", "Digital LED Clock", "Sleek black wall clock with glowing red digits.", 150, "#0F172A", "#EF4444"},
    {"cuckoo_clock", "Wooden Cuckoo Clock", "Cozy chalet clock with swinging brass pendulum.", 300, "#78350F", "#F59E0B"},
    {"neon_ring", "Neon Cyber Clock", "Minimalist dark ring with glowing cyan/pink glow.", 500, "#1E1B4B", "#38BDF8"},
    {"cat_pendulum", "Kit-Cat Wall Clock", "Retro black cat clock with wagging tail pendulum.", 750, "#18181B", "#FACC15"},
    {"ships_wheel_clock", "Ship's Wheel Clock", "Pirate Pack — wooden helm wheel framing a brass nautical clock.", 300, "#78350F", "#F59E0B"},
    {"orbital_clock", "Orbital Mission Clock", "Space Station Pack — brushed steel housing with glowing cyan mission time.", 300, "#1E293B", "#38BDF8"},
    {"synth_clock", "Synthwave Sunset Clock", "Synthwave Pack — glowing magenta & amber retro horizon wall dial.", 300, "#311042", "#EC4899"},
  };
  return kList;
}

inline const std::vector<RoomSurfaceDef>& allWalls() {
  static const std::vector<RoomSurfaceDef> kList = {
    {"none", "No Wall (Transparent)", "Keep the backdrop transparent.", 0, "#334155", "#64748B"},
    {"warm_cream", "Warm Cream Plaster", "Cozy sunlit plaster wall with oak baseboard.", 0, "#EFE7DA", "#8C6D53"},
    {"slate_studio", "Matte Slate Wall", "Modern dark blue-gray studio backdrop.", 50, "#263040", "#1E293B"},
    {"red_brick", "Exposed Red Brick", "Classic loft red brickwork with mortar lines.", 150, "#8B3A2B", "#5C241B"},
    {"sage_wainscot", "Sage Wainscoting", "Calming sage green wall with cream paneling.", 250, "#6B8E78", "#E5DFD3"},
    {"shoji_wall", "Japanese Shoji Wall", "Warm rice-paper lattice panels framed in cedar.", 300, "#F5EFE0", "#784421"},
    {"wood_slats", "Acoustic Wood Slats", "Vertical walnut slats over dark acoustic felt.", 400, "#6B4423", "#1E293B"},
    {"pastel_stripes", "Pastel Wallpaper", "Soft cream & dusty-blue vertical stripes.", 550, "#DCE7F2", "#C0D2E4"},
    {"concrete_loft", "Industrial Concrete", "Architectural textured gray concrete panels.", 700, "#64748B", "#475569"},
    {"midnight_stars", "Starry Night Wall", "Deep midnight navy wallpaper with gold stars.", 900, "#131B36", "#FACC15"},
    {"cyber_grid", "Cyberpunk Grid Wall", "Dark violet wall with glowing neon grid lines.", 1100, "#1A1033", "#EC4899"},
    {"gothic_stone", "Castle Stone Wall", "Medieval hewn stone blocks for fantasy/spooky rooms.", 1300, "#475569", "#334155"},
    {"cabin_planks", "Ship Cabin Planks", "Pirate Pack — horizontal oak hull planks with brass rivets.", 300, "#6B3E26", "#D97706"},
    {"metallic_cabin", "Metallic Station Bulkhead", "Space Station Pack — riveted titanium station hull panels with hazard trim.", 300, "#475569", "#38BDF8"},
    {"laser_grid_wall", "Laser Grid Room", "Synthwave Pack — deep ultraviolet dusk sky with glowing magenta laser lines.", 300, "#240B36", "#EC4899"},
  };
  return kList;
}

inline const std::vector<RoomSurfaceDef>& allFloors() {
  static const std::vector<RoomSurfaceDef> kList = {
    {"none", "No Floor (Transparent)", "Keep the floor transparent.", 0, "#334155", "#64748B"},
    {"oak_planks", "Warm Oak Planks", "Classic horizontal natural oak floorboards.", 0, "#9C7A5B", "#7A5C40"},
    {"dark_walnut_floor", "Dark Espresso Parquet", "Rich dark walnut studio wood flooring.", 50, "#4A3224", "#332117"},
    {"checker_tile", "Retro Checkerboard", "Classic cream & charcoal tiled studio floor.", 150, "#E2E8F0", "#334155"},
    {"cozy_rug", "Woven Studio Rug", "Oak flooring topped with a cozy rust-cream rug.", 250, "#B45309", "#FEF3C7"},
    {"herringbone_parquet", "Herringbone Parquet", "Classic diagonal warm honey-oak wood parquet.", 300, "#B08253", "#855D37"},
    {"slate_tile", "Modern Slate Tiles", "Cool architectural charcoal stone tiles.", 400, "#475569", "#334155"},
    {"tatami_mat", "Japanese Tatami Mats", "Woven straw tatami with dark green borders.", 550, "#C7B98B", "#14532D"},
    {"terracotta_tile", "Terracotta Tiles", "Warm Mediterranean clay square tiles.", 700, "#C26D4A", "#9A4E31"},
    {"plush_carpet", "Midnight Carpet", "Soft speckled navy studio carpet.", 900, "#1E293B", "#334155"},
    {"cyber_floor", "Neon Grid Floor", "Dark glossy floor with glowing cyan grid.", 1100, "#0F172A", "#38BDF8"},
    {"cobblestone", "Castle Cobblestone", "Medieval flagstone floor blocks.", 1300, "#52525B", "#3F3F46"},
    {"teak_deck", "Teak Ship Deck", "Pirate Pack — caulked golden-brown maritime teak deck planks.", 300, "#A16207", "#713F12"},
    {"station_grating", "Station Deck Grating", "Space Station Pack — industrial steel deck mesh with cyan underglow.", 300, "#334155", "#38BDF8"},
    {"laser_grid_floor", "Neon Horizon Floor", "Synthwave Pack — reflective dark floor with pulsing magenta/cyan laser grid.", 300, "#160726", "#EC4899"},
  };
  return kList;
}

inline const std::vector<AchievementDef>& allAchievements() {
  static const std::vector<AchievementDef> kList = {
    {"first_steps", "First Morning Brew", "Log your first 25 privacy-counted keystrokes.", "25 total keys", "#38BDF8"},
    {"thousand_club", "1,000 Club", "Accumulate 1,000 total keystrokes.", "1,000 total keys", "#22C55E"},
    {"ten_thousand", "10,000 Legend", "Reach 10,000 total keystrokes.", "10,000 total keys", "#A855F7"},
    {"steady_rhythm", "Steady Rhythm", "Hit a 25-keystroke continuous combo.", "25+ combo", "#3DAEE9"},
    {"flow_state", "Into the Flow", "Reach 160+ KPM typing speed.", "160+ peak KPM", "#10B981"},
    {"overdrive_burst", "Overdrive Sprinter", "Trigger Overdrive at 280+ KPM.", "280+ peak KPM", "#F67400"},
    {"night_owl", "Night Owl", "Type during late-night hours (00:00–04:59).", "Late-night typing", "#6366F1"},
    {"goal_crusher", "Goal Crusher", "Complete your daily keystroke target.", "Hit daily goal", "#FACC15"},
    {"pet_lover", "Best Friend", "Pet your floor mascot 5 times.", "5 mascot pets", "#EC4899"},
    {"pomodoro_pro", "Deep Focus", "Complete a Pomodoro focus session.", "1 Pomodoro sprint", "#EF4444"},
  };
  return kList;
}

inline const std::vector<MonitorDef>& allMonitors() {
  static const std::vector<MonitorDef> kList = {
    {"black", "Matte Black Display", "Sleek dark obsidian bezel & stand.", 0, "#1E293B", "#334155"},
    {"silver", "Brushed Silver Display", "Minimalist anodized aluminum studio monitor.", 150, "#CBD5E1", "#94A3B8"},
    {"white", "Minimal White Display", "Crisp matte white bezel & clean pedestal.", 300, "#F8FAFC", "#E2E8F0"},
    {"crt", "Retro Beige CRT", "Chunky 90s curved CRT monitor with green LED.", 500, "#D6CFC2", "#B5ACA0"},
    {"holo_glass", "Holographic Glass Display", "Translucent cyan frameless display with glowing base.", 700, "#38BDF8", "#0EA5E9"},
    {"ultrawide", "Curved Ultrawide", "Extra-wide battlestation monitor with accent chin.", 900, "#0F172A", "#38BDF8"},
    {"brass_nautical", "Brass Nautical Display", "Pirate Pack — riveted antique brass monitor with compass bezel.", 300, "#B45309", "#FACC15"},
    {"space_hud", "Orbital HUD Display", "Space Station Pack — titanium flight-deck monitor with cyan telemetry LEDs.", 300, "#64748B", "#38BDF8"},
  };
  return kList;
}

inline const std::vector<ScreenAnimDef>& allScreenAnims() {
  static const std::vector<ScreenAnimDef> kList = {
    {"code", "Live Code Editor", "Syntax-highlighted code lines reacting to typing.", 0, "#3DAEE9"},
    {"matrix", "Matrix Digital Rain", "Cascading emerald green Matrix code columns.", 100, "#22C55E"},
    {"terminal", "Retro Green Terminal", "Classic phosphor command prompt with blinking cursor.", 250, "#4ADE80"},
    {"waveform", "KPM Audio Visualizer", "Bouncing neon equalizer bars pulsing with cadence.", 450, "#A855F7"},
    {"starfield", "Pixel Starfield", "Drifting deep-space stars accelerating in Overdrive.", 750, "#FACC15"},
    // Special Pack Screen Animations
    {"radar_scan", "Tactical Radar Scan", "Superhero Pack — sweeping green/cyan sonar with blips.", 300, "#22C55E"},
    {"arcane_runes", "Floating Arcane Runes", "Fantasy Pack — glowing mystic violet & gold sigils.", 300, "#C084FC"},
    {"haunted_static", "Haunted CRT Glitch", "Halloween Pack — eerie phantom eyes & purple static.", 300, "#A855F7"},
    {"treasure_map", "Treasure Map", "Pirate Pack — animated parchment sea chart with blinking red X.", 300, "#F59E0B"},
    {"synthwave_sun", "Outrun Sunset Grid", "Synthwave Pack — striped golden-pink 80s sun setting over neon horizon.", 300, "#EC4899"},
  };
  return kList;
}

inline const std::vector<ThemePackDef>& allThemePacks() {
  static const std::vector<ThemePackDef> kList = {
    {
      "superheroes", "Superheroes Pack", "HERO HQ",
      "Caped Vigilante, Crimson & Gold Suit, Command Console, Super Pup, Signal Beacon, Rooftop Spotlight, Tactical Radar, Neon Clock & Cyber Room.",
      300, 0, "#DC2626",
      "pixel_hero", "hero_suit", "hero_command", "super_pup", "hero_rooftop", "ultrawide", "radar_scan", "hero_beacon",
      "neon_ring", "cyber_grid", "cyber_floor"
    },
    {
      "fantasy", "Fantasy Realm Pack", "ARCANE",
      "High Elf Archmage, Emerald Tunic, Enchanted Rune Desk, Ember Phoenix, Crystal Ball, Castle Arch, Arcane Runes, Cuckoo Clock & Stone Room.",
      300, 0, "#10B981",
      "elf_mage", "elven_tunic", "enchanted_oak", "mini_phoenix", "castle_tower", "black", "arcane_runes", "crystal_ball",
      "cuckoo_clock", "gothic_stone", "cobblestone"
    },
    {
      "halloween", "Halloween Horrors Pack", "SPOOKY",
      "Count Pixel (plus Spooky Skeleton), Velvet Cape, Haunted Manor Desk, Friendly Ghost, Cauldron, Blood Moon, Glitch, Kit-Cat Clock & Gothic Room.",
      300, 10, "#A855F7",
      "pixel_vampire", "vampire_cape", "haunted_coffin", "spooky_ghost", "haunted_graveyard", "crt", "haunted_static", "bubbling_cauldron",
      "cat_pendulum", "gothic_stone", "dark_walnut_floor"
    },
    {
      "pirate", "High Seas Pirate Pack", "AHOY",
      "Captain Pixel, Captain's Sea Coat, Ship's Quarterdeck, Pixel Parrot, Treasure Chest, Ocean Porthole, Brass Display, Treasure Map, Ship's Wheel Clock & Cabin Room.",
      300, 0, "#D97706",
      "pixel_pirate", "pirate_coat", "ship_quarterdeck", "pixel_parrot", "ship_porthole", "brass_nautical", "treasure_map", "treasure_chest",
      "ships_wheel_clock", "cabin_planks", "teak_deck"
    },
    {
      "space_station", "Space Station Pack", "ORBIT",
      "Space Astronaut, Orbital Commander Suit, Command Console, Mini Mars Rover, Hologram Planet, Mars Orbit Porthole, Orbital HUD, Starfield, Mission Clock & Metallic Cabin.",
      300, 0, "#0EA5E9",
      "astronaut", "orbital_flightsuit", "orbital_console", "mini_rover", "mars_porthole", "space_hud", "starfield", "holo_planet",
      "orbital_clock", "metallic_cabin", "station_grating"
    },
    {
      "synthwave", "Retro 80s Synthwave Pack", "1984",
      "Neon Visor Rider, Outrun Bomber, Neon Desk, Synthwave Cat, Cassette Boombox, Retro Arcade Cabinet, Beige CRT, Outrun Sunset, Sunset Clock & Laser Grid Room.",
      300, 0, "#EC4899",
      "neon_rider", "synthwave_bomber", "outrun_desk", "neon_cat", "arcade_cabinet", "crt", "synthwave_sun", "retro_boombox",
      "synth_clock", "laser_grid_wall", "laser_grid_floor"
    },
  };
  return kList;
}

inline const std::vector<ColorSwatchDef>& allColorSwatches() {
  static const std::vector<ColorSwatchDef> kList = {
    {"default", "Outfit Default", ""},
    {"breeze", "Breeze Blue", "#3DAEE9"},
    {"emerald", "Emerald", "#27AE60"},
    {"amber", "Amber", "#F67400"},
    {"rose", "Rose", "#E84393"},
    {"violet", "Violet", "#8E44AD"},
    {"crimson", "Crimson", "#DA4453"},
    {"teal", "Teal", "#1ABC9C"},
    {"mint", "Mint", "#55EFC4"},
    {"gold", "Gold", "#F1C40F"},
    {"charcoal", "Charcoal", "#323842"},
    {"cream", "Cream", "#D8CFC0"},
  };
  return kList;
}

inline const OutfitDef& findOutfit(const QString& id) {
  for (const auto& o : allOutfits()) {
    if (id == QLatin1String(o.id)) {
      return o;
    }
  }
  return allOutfits().front();
}

inline const DesktopDef& findDesktop(const QString& id) {
  for (const auto& d : allDesktops()) {
    if (id == QLatin1String(d.id)) {
      return d;
    }
  }
  return allDesktops().front();
}

} // namespace keytap
