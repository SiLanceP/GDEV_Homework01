#pragma once

#include <raylib.h>
#include <raymath.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

const float MAP_SCALE = 4.0f; //16px tile * 4 = 64px world tile
const Color ARENA_VOID_COLOR = { 29, 28, 43, 255 };

struct MapTile {
    int id = 0;
    int x = 0;
    int y = 0;
};

struct MapLayer {
    std::string name;
    bool collider = false;
    std::vector<MapTile> tiles;
};

struct ArenaMap {
    int tile_size = 16;
    int map_width = 0;
    int map_height = 0;
    float scale = MAP_SCALE;
    Texture2D spritesheet = {};
    std::vector<MapLayer> layers;
    std::vector<bool> solid;
    Rectangle camera_bounds = { 0.0f, 0.0f, 1280.0f, 720.0f };
    Rectangle floor_bounds = { 0.0f, 0.0f, 1280.0f, 720.0f };
    bool loaded = false;
};

inline void SkipJsonWs(const std::string& s, size_t& pos) {
    while (pos < s.size() && std::isspace((unsigned char)s[pos])) {
        pos++;
    }
}

inline bool ParseJsonString(const std::string& s, size_t& pos, std::string& out) {
    SkipJsonWs(s, pos);
    if (pos >= s.size() || s[pos] != '"') return false;
    pos++;
    out.clear();
    while (pos < s.size()) {
        char c = s[pos++];
        if (c == '"') return true;
        if (c == '\\' && pos < s.size()) {
            char esc = s[pos++];
            if (esc == 'n') out.push_back('\n');
            else if (esc == 't') out.push_back('\t');
            else out.push_back(esc);
        } else {
            out.push_back(c);
        }
    }
    return false;
}

inline bool ParseJsonInt(const std::string& s, size_t& pos, int& out) {
    SkipJsonWs(s, pos);
    if (pos >= s.size()) return false;
    if (s[pos] == '"') {
        std::string str;
        if (!ParseJsonString(s, pos, str) || str.empty()) return false;
        out = std::atoi(str.c_str());
        return true;
    }
    size_t start = pos;
    if (s[pos] == '-') pos++;
    while (pos < s.size() && std::isdigit((unsigned char)s[pos])) pos++;
    if (pos == start) return false;
    out = std::atoi(s.substr(start, pos - start).c_str());
    return true;
}

inline bool ParseJsonBool(const std::string& s, size_t& pos, bool& out) {
    SkipJsonWs(s, pos);
    if (s.compare(pos, 4, "true") == 0) {
        out = true;
        pos += 4;
        return true;
    }
    if (s.compare(pos, 5, "false") == 0) {
        out = false;
        pos += 5;
        return true;
    }
    return false;
}

inline void SkipJsonValue(const std::string& s, size_t& pos) {
    SkipJsonWs(s, pos);
    if (pos >= s.size()) return;
    if (s[pos] == '"') {
        std::string tmp;
        ParseJsonString(s, pos, tmp);
        return;
    }
    if (s[pos] == '{' || s[pos] == '[') {
        char open = s[pos];
        char close = (open == '{') ? '}' : ']';
        int depth = 1;
        pos++;
        while (pos < s.size() && depth > 0) {
            if (s[pos] == '"') {
                std::string tmp;
                ParseJsonString(s, pos, tmp);
            } else {
                if (s[pos] == open) depth++;
                else if (s[pos] == close) depth--;
                pos++;
            }
        }
        return;
    }
    while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']' && !std::isspace((unsigned char)s[pos])) {
        pos++;
    }
}

inline bool ParseMapTile(const std::string& s, size_t& pos, MapTile& tile) {
    SkipJsonWs(s, pos);
    if (pos >= s.size() || s[pos] != '{') return false;
    pos++;
    while (pos < s.size()) {
        SkipJsonWs(s, pos);
        if (pos < s.size() && s[pos] == '}') { pos++; return true; }
        std::string key;
        if (!ParseJsonString(s, pos, key)) return false;
        SkipJsonWs(s, pos);
        if (pos >= s.size() || s[pos] != ':') return false;
        pos++;
        if (key == "id") {
            if (!ParseJsonInt(s, pos, tile.id)) return false;
        } else if (key == "x") {
            if (!ParseJsonInt(s, pos, tile.x)) return false;
        } else if (key == "y") {
            if (!ParseJsonInt(s, pos, tile.y)) return false;
        } else {
            SkipJsonValue(s, pos);
        }
        SkipJsonWs(s, pos);
        if (pos < s.size() && s[pos] == ',') pos++;
    }
    return false;
}

inline bool ParseMapLayer(const std::string& s, size_t& pos, MapLayer& layer) {
    SkipJsonWs(s, pos);
    if (pos >= s.size() || s[pos] != '{') return false;
    pos++;
    while (pos < s.size()) {
        SkipJsonWs(s, pos);
        if (pos < s.size() && s[pos] == '}') { pos++; return true; }
        std::string key;
        if (!ParseJsonString(s, pos, key)) return false;
        SkipJsonWs(s, pos);
        if (pos >= s.size() || s[pos] != ':') return false;
        pos++;
        if (key == "name") {
            if (!ParseJsonString(s, pos, layer.name)) return false;
        } else if (key == "collider") {
            if (!ParseJsonBool(s, pos, layer.collider)) return false;
        } else if (key == "tiles") {
            SkipJsonWs(s, pos);
            if (pos >= s.size() || s[pos] != '[') return false;
            pos++;
            while (pos < s.size()) {
                SkipJsonWs(s, pos);
                if (pos < s.size() && s[pos] == ']') { pos++; break; }
                MapTile tile;
                if (!ParseMapTile(s, pos, tile)) return false;
                layer.tiles.push_back(tile);
                SkipJsonWs(s, pos);
                if (pos < s.size() && s[pos] == ',') pos++;
            }
        } else {
            SkipJsonValue(s, pos);
        }
        SkipJsonWs(s, pos);
        if (pos < s.size() && s[pos] == ',') pos++;
    }
    return false;
}

inline bool LoadArenaMap(ArenaMap& map, const std::string& json_path, const std::string& sheet_path, int fallback_w = 1280, int fallback_h = 720) {
    map = ArenaMap{};

    std::ifstream file(json_path);
    if (!file.is_open()) return false;
    std::ostringstream buffer;
    buffer << file.rdbuf();
    std::string s = buffer.str();

    size_t pos = 0;
    SkipJsonWs(s, pos);
    if (pos >= s.size() || s[pos] != '{') return false;
    pos++;

    while (pos < s.size()) {
        SkipJsonWs(s, pos);
        if (pos < s.size() && s[pos] == '}') { pos++; break; }
        std::string key;
        if (!ParseJsonString(s, pos, key)) return false;
        SkipJsonWs(s, pos);
        if (pos >= s.size() || s[pos] != ':') return false;
        pos++;
        if (key == "tileSize") {
            if (!ParseJsonInt(s, pos, map.tile_size)) return false;
        } else if (key == "mapWidth") {
            if (!ParseJsonInt(s, pos, map.map_width)) return false;
        } else if (key == "mapHeight") {
            if (!ParseJsonInt(s, pos, map.map_height)) return false;
        } else if (key == "layers") {
            SkipJsonWs(s, pos);
            if (pos >= s.size() || s[pos] != '[') return false;
            pos++;
            while (pos < s.size()) {
                SkipJsonWs(s, pos);
                if (pos < s.size() && s[pos] == ']') { pos++; break; }
                MapLayer layer;
                if (!ParseMapLayer(s, pos, layer)) return false;
                map.layers.push_back(std::move(layer));
                SkipJsonWs(s, pos);
                if (pos < s.size() && s[pos] == ',') pos++;
            }
        } else {
            SkipJsonValue(s, pos);
        }
        SkipJsonWs(s, pos);
        if (pos < s.size() && s[pos] == ',') pos++;
    }

    if (map.tile_size <= 0 || map.map_width <= 0 || map.map_height <= 0 || map.layers.empty()) {
        return false;
    }

    map.spritesheet = LoadTexture(sheet_path.c_str());
    if (map.spritesheet.id != 0) {
        SetTextureFilter(map.spritesheet, TEXTURE_FILTER_POINT);
    }

    map.solid.assign((size_t)(map.map_width * map.map_height), false);
    for (const auto& layer : map.layers) {
        if (!layer.collider && layer.name != "Wall") continue;
        for (const auto& t : layer.tiles) {
            if (t.x >= 0 && t.x < map.map_width && t.y >= 0 && t.y < map.map_height) {
                map.solid[(size_t)(t.y * map.map_width + t.x)] = true;
            }
        }
    }

    float st = (float)map.tile_size * map.scale;
    int c_min_x = map.map_width, c_max_x = -1, c_min_y = map.map_height, c_max_y = -1;
    int f_min_x = map.map_width, f_max_x = -1, f_min_y = map.map_height, f_max_y = -1;

    for (const auto& layer : map.layers) {
        if (layer.name != "Floor") continue;
        for (const auto& t : layer.tiles) {
            if (t.x < 0 || t.x >= map.map_width || t.y < 0 || t.y >= map.map_height) continue;
            c_min_x = std::min(c_min_x, t.x);
            c_max_x = std::max(c_max_x, t.x);
            c_min_y = std::min(c_min_y, t.y);
            c_max_y = std::max(c_max_y, t.y);
            if (!map.solid[(size_t)(t.y * map.map_width + t.x)]) {
                f_min_x = std::min(f_min_x, t.x);
                f_max_x = std::max(f_max_x, t.x);
                f_min_y = std::min(f_min_y, t.y);
                f_max_y = std::max(f_max_y, t.y);
            }
        }
    }

    if (c_max_x >= c_min_x && c_max_y >= c_min_y) {
        map.camera_bounds = { c_min_x * st, c_min_y * st, (c_max_x - c_min_x + 1) * st, (c_max_y - c_min_y + 1) * st };
    } else {
        map.camera_bounds = { 0.0f, 0.0f, map.map_width * st, map.map_height * st };
    }

    if (f_max_x < f_min_x || f_max_y < f_min_y) {
        for (int ty = 0; ty < map.map_height; ty++) {
            for (int tx = 0; tx < map.map_width; tx++) {
                if (!map.solid[(size_t)(ty * map.map_width + tx)]) {
                    f_min_x = std::min(f_min_x, tx);
                    f_max_x = std::max(f_max_x, tx);
                    f_min_y = std::min(f_min_y, ty);
                    f_max_y = std::max(f_max_y, ty);
                }
            }
        }
    }

    if (f_max_x >= f_min_x && f_max_y >= f_min_y) {
        map.floor_bounds = { f_min_x * st, f_min_y * st, (f_max_x - f_min_x + 1) * st, (f_max_y - f_min_y + 1) * st };
    } else {
        map.floor_bounds = { 0.0f, 0.0f, (float)fallback_w, (float)fallback_h };
    }

    map.loaded = (map.spritesheet.id != 0);
    return map.loaded;
}

inline void UnloadArenaMap(ArenaMap& map) {
    if (map.spritesheet.id != 0) {
        UnloadTexture(map.spritesheet);
        map.spritesheet = {};
    }
    map.loaded = false;
}

inline Camera2D InitArenaCamera(Vector2 target, int screen_width, int screen_height) {
    Camera2D cam{};
    cam.offset = Vector2{ screen_width * 0.5f, screen_height * 0.5f };
    cam.target = Vector2{ roundf(target.x), roundf(target.y) };
    cam.rotation = 0.0f;
    cam.zoom = 1.0f;
    return cam;
}

inline void UpdateArenaCamera(Camera2D& camera, const ArenaMap& map, Vector2 focus, int screen_width, int screen_height) {
    float half_w = (screen_width * 0.5f) / camera.zoom;
    float half_h = (screen_height * 0.5f) / camera.zoom;

    float min_x = map.camera_bounds.x + half_w;
    float max_x = map.camera_bounds.x + map.camera_bounds.width - half_w;
    float min_y = map.camera_bounds.y + half_h;
    float max_y = map.camera_bounds.y + map.camera_bounds.height - half_h;

    float tx = (min_x <= max_x) ? Clamp(focus.x, min_x, max_x) : (map.camera_bounds.x + map.camera_bounds.width * 0.5f);
    float ty = (min_y <= max_y) ? Clamp(focus.y, min_y, max_y) : (map.camera_bounds.y + map.camera_bounds.height * 0.5f);
    camera.target = Vector2{ roundf(tx), roundf(ty) };
}

inline Rectangle GetCameraWorldRect(const Camera2D& camera, int screen_width, int screen_height) {
    return Rectangle{
        camera.target.x - camera.offset.x / camera.zoom,
        camera.target.y - camera.offset.y / camera.zoom,
        screen_width / camera.zoom,
        screen_height / camera.zoom
    };
}

inline void DrawArenaMap(const ArenaMap& map, const Camera2D& camera, int screen_width, int screen_height) {
    if (!map.loaded) return;

    int cols = std::max(1, map.spritesheet.width / map.tile_size);
    float st = (float)map.tile_size * map.scale;
    Rectangle view_rect = GetCameraWorldRect(camera, screen_width, screen_height);

    int min_tx = std::max(0, (int)floorf(view_rect.x / st) - 1);
    int max_tx = std::min(map.map_width - 1, (int)ceilf((view_rect.x + view_rect.width) / st) + 1);
    int min_ty = std::max(0, (int)floorf(view_rect.y / st) - 1);
    int max_ty = std::min(map.map_height - 1, (int)ceilf((view_rect.y + view_rect.height) / st) + 1);

    //render layers back-to-front (Floor -> Wall -> Objects)
    for (int li = (int)map.layers.size() - 1; li >= 0; li--) {
        const MapLayer& layer = map.layers[li];
        for (const MapTile& t : layer.tiles) {
            if (t.x < min_tx || t.x > max_tx || t.y < min_ty || t.y > max_ty) continue;
            Rectangle src{
                (float)((t.id % cols) * map.tile_size),
                (float)((t.id / cols) * map.tile_size),
                (float)map.tile_size,
                (float)map.tile_size
            };
            Rectangle dst{ t.x * st, t.y * st, st, st };
            DrawTexturePro(map.spritesheet, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
        }
    }
}

inline bool IsTileSolid(const ArenaMap& map, int tx, int ty) {
    if (tx < 0 || tx >= map.map_width || ty < 0 || ty >= map.map_height) return true;
    return map.solid[(size_t)(ty * map.map_width + tx)];
}

inline bool CollidesWithMap(const ArenaMap& map, Vector2 pos, float radius, int fallback_w = 1280, int fallback_h = 720) {
    if (!map.loaded) {
        return pos.x - radius < 0.0f || pos.x + radius > fallback_w ||
               pos.y - radius < 0.0f || pos.y + radius > fallback_h;
    }

    float st = (float)map.tile_size * map.scale;
    int min_tx = (int)floorf((pos.x - radius) / st);
    int max_tx = (int)floorf((pos.x + radius) / st);
    int min_ty = (int)floorf((pos.y - radius) / st);
    int max_ty = (int)floorf((pos.y + radius) / st);

    for (int ty = min_ty; ty <= max_ty; ty++) {
        for (int tx = min_tx; tx <= max_tx; tx++) {
            if (!IsTileSolid(map, tx, ty)) continue;
            Rectangle tile_rect{ tx * st, ty * st, st, st };
            if (CheckCollisionCircleRec(pos, radius, tile_rect)) {
                return true;
            }
        }
    }
    return false;
}

inline void ResolveCircleMapCollision(const ArenaMap& map, Vector2& pos, float radius, int fallback_w = 1280, int fallback_h = 720) {
    if (!map.loaded) {
        pos.x = Clamp(pos.x, radius, fallback_w - radius);
        pos.y = Clamp(pos.y, radius, fallback_h - radius);
        return;
    }

    float st = (float)map.tile_size * map.scale;
    int min_tx = (int)floorf((pos.x - radius) / st);
    int max_tx = (int)floorf((pos.x + radius) / st);
    int min_ty = (int)floorf((pos.y - radius) / st);
    int max_ty = (int)floorf((pos.y + radius) / st);

    struct TileHit {
        Rectangle rect;
        float dist_sq;
    };
    std::vector<TileHit> hits;

    for (int ty = min_ty; ty <= max_ty; ty++) {
        for (int tx = min_tx; tx <= max_tx; tx++) {
            if (!IsTileSolid(map, tx, ty)) continue;
            Rectangle r{ tx * st, ty * st, st, st };
            float cx = Clamp(pos.x, r.x, r.x + r.width);
            float cy = Clamp(pos.y, r.y, r.y + r.height);
            float dx = pos.x - cx;
            float dy = pos.y - cy;
            float d2 = dx * dx + dy * dy;
            if (d2 < radius * radius) {
                hits.push_back(TileHit{ r, d2 });
            }
        }
    }

    //resolve closest contacts first so sliding along straight walls never snags corners
    std::sort(hits.begin(), hits.end(), [](const TileHit& a, const TileHit& b) {
        return a.dist_sq < b.dist_sq;
    });

    for (const TileHit& hit : hits) {
        float cx = Clamp(pos.x, hit.rect.x, hit.rect.x + hit.rect.width);
        float cy = Clamp(pos.y, hit.rect.y, hit.rect.y + hit.rect.height);
        float dx = pos.x - cx;
        float dy = pos.y - cy;
        float dist_sq = dx * dx + dy * dy;
        if (dist_sq >= radius * radius) continue;

        if (dist_sq > 0.0001f) {
            float dist = sqrtf(dist_sq);
            float overlap = radius - dist;
            pos.x += (dx / dist) * overlap;
            pos.y += (dy / dist) * overlap;
        } else {
            Vector2 arena_center{
                map.floor_bounds.x + map.floor_bounds.width * 0.5f,
                map.floor_bounds.y + map.floor_bounds.height * 0.5f
            };
            Vector2 away = Vector2Subtract(arena_center, pos);
            if (Vector2LengthSqr(away) > 0.0001f) {
                away = Vector2Normalize(away);
            } else {
                away = Vector2{ 0.0f, 1.0f };
            }
            pos = Vector2Add(pos, Vector2Scale(away, radius));
        }
    }
}
