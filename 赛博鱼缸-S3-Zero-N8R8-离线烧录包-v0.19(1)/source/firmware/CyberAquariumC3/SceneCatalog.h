#pragma once
#include <cstddef>
#include <cstring>

enum class SceneStyle { Symbols, Pixels, NeonRay, CompleteReef, Dandelion, Botanical, Cosmos, EarthMoon, SolarSystem, Andromeda, JellyfishChase, Planet, EcoReef, HolidayTree };
struct SceneInfo {
  const char *id;
  const char *name;
  const char *description;
  SceneStyle style;
  int fishCount;
  float marginX;
  float minY = -1;
  float maxY = 176;
  float speedScale = 1;
  bool feedEnabled = true;
  int assetIndex = -1;
};

// Stable IDs are persisted in NVS. New compiled scenes are registered here;
// never change an existing ID just because its display name changes.
static constexpr SceneInfo SCENES[] = {
  {"eco_reef", "生态图鉴鱼缸", "20种海洋生物图鉴+手绘鱼共游，支持昼夜光影、沉底/浮水投喂与天气联动。",
   SceneStyle::EcoReef, 5, 22, -1, 176, 1, true},
  {"holiday_tree", "全息圣诞树烟花", "3D旋转粒子圣诞树与物理重力烟花秀，纯黑底适配45°全息棱镜。",
   SceneStyle::HolidayTree, 0, 22, -1, 176, 1, false},
  {"symbol_reef", "符号鱼缸", "四条字符小鱼穿过气泡，水草、细枝珊瑚和碎石点缀缸底。",
   SceneStyle::Symbols, 4, 48},
  {"complete_reef", "荧光鱼缸", "鳐鱼、小丑鱼、神仙鱼和水母自由巡游，珊瑚与水草轻轻摇曳。",
   SceneStyle::CompleteReef, 3, 22, -1, 176, 1, false},
  {"dandelion", "蒲公英", "细密绒毛凝成一颗轻盈的白色花球，静静悬浮。",
   SceneStyle::Dandelion, 0, 22, -1, 176, 1, false},
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(AQUARIUM_C3_SCENE_TEST)
#if !defined(AQUARIUM_S3_DUAL_OTA)
  {"jellyfish_chase", "抓水母", "海绵宝宝和派大星挥动网兜追逐粉色水母，霓虹描边与轻柔海草交织成一场水下游戏。",
   SceneStyle::JellyfishChase, 0, 22, -1, 176, 1, false},
  {"blue_flower", "西伯利亚燕草", "蓝色花瓣舒展，细致的脉络围绕浅色花蕊。",
   SceneStyle::Botanical, 0, 22, -1, 176, 1, false, 0},
  {"red_rose", "玫瑰", "绒红花瓣层层相拥，留住一朵玫瑰的盛放时刻。",
   SceneStyle::Botanical, 0, 22, -1, 176, 1, false, 1},
  {"golden_seed_head", "矢车菊", "金棕色苞片与细丝交织，呈现干燥标本的自然纹理。",
   SceneStyle::Botanical, 0, 22, -1, 176, 1, false, 2},
  {"pine_cone", "松果", "自然木质纹理与层叠开放鳞片。黑底静态展示，不支持投喂。",
   SceneStyle::Botanical, 0, 22, -1, 176, 1, false, 3},
  {"pink_flower_sprig", "夏樱", "粉紫花簇沿纤细枝条舒展，轻柔而疏朗。",
   SceneStyle::Botanical, 0, 22, -1, 176, 1, false, 4},
#endif
  {"cosmos_saturn", "土星", "暖金星球缓慢自转，星环流转，三颗卫星环绕公转。",
   SceneStyle::Cosmos, 0, 22, -1, 176, 1, false},
  {"earth_moon", "地球与月亮", "蓝色地球被云层和大气环绕，小小月亮沿轨道运行。",
   SceneStyle::EarthMoon, 0, 22, -1, 176, 1, false},
  {"solar_system", "太阳系", "八颗行星围绕太阳公转，轨道与速度采用适合观赏的艺术比例。",
   SceneStyle::SolarSystem, 0, 22, -1, 176, 1, false},
#if !defined(AQUARIUM_S3_DUAL_OTA)
  {"planet_mercury", "水星", "银灰陨石坑与明亮射纹随球面缓慢自转，展示时间采用艺术比例。",
   SceneStyle::Planet, 0, 22, -1, 176, 1, false, 0},
  {"planet_venus", "金星", "奶金色浓密云层逆向旋转，云带轻柔流动。",
   SceneStyle::Planet, 0, 22, -1, 176, 1, false, 1},
  {"planet_mars", "火星", "铁锈红地貌缓慢自转，火卫一与火卫二前后环绕。",
   SceneStyle::Planet, 0, 22, -1, 176, 1, false, 2},
  {"planet_jupiter", "木星", "云带与大红斑流转，四颗伽利略卫星环绕，细尘环若隐若现。",
   SceneStyle::Planet, 0, 22, -1, 176, 1, false, 3},
  {"planet_uranus", "天王星", "冰青球体逆向自转，五颗主要卫星环绕，细环前后交织。",
   SceneStyle::Planet, 0, 22, -1, 176, 1, false, 4},
  {"planet_neptune", "海王星", "深蓝云层与风暴流转，海卫一逆行公转，淡环带有微亮弧段。",
   SceneStyle::Planet, 0, 22, -1, 176, 1, false, 5},
#endif
#endif
};
static constexpr size_t SCENE_COUNT = sizeof(SCENES) / sizeof(SCENES[0]);
inline const char *sceneCategory(const SceneInfo &scene) {
  switch(scene.style) {
    case SceneStyle::Dandelion: case SceneStyle::Botanical: return "plants";
    case SceneStyle::HolidayTree: return "holiday";
    case SceneStyle::Cosmos: case SceneStyle::EarthMoon: case SceneStyle::SolarSystem: case SceneStyle::Planet: return "cosmos";
    default: return "ocean";
  }
}
inline bool sceneAnimated(const SceneInfo &scene) {
  return scene.style!=SceneStyle::Dandelion && scene.style!=SceneStyle::Botanical;
}
inline const SceneInfo *findScene(const char *id) {
  if (!id) return nullptr;
  for (const auto &scene : SCENES) if (std::strcmp(scene.id, id) == 0) return &scene;
  return nullptr;
}
inline const SceneInfo &defaultScene() { return SCENES[0]; }

// Retired saved IDs map to retained scenes; unknown values use the board default.
inline const SceneInfo &restoreScene(const char *id, const SceneInfo &fallback) {
  if (const auto *scene=findScene(id)) return *scene;
  if (id && std::strcmp(id,"pixel_reef")==0) return *findScene("symbol_reef");
  if (id && std::strcmp(id,"neon_ray")==0) return *findScene("complete_reef");
  return fallback;
}
