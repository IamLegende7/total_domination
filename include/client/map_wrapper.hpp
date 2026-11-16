#pragma once

#include <SDL3/SDL_stdinc.h>
#include <vector>
#include <tuple>
#include "BS_thread_pool.hpp"
#include <memory>
#include <atomic>

#include "renderring/render_agent.hpp"

#include "utils/logger.hpp"

#include "settings/main.hpp"

#include "player_wrapper.hpp"

#include "agents.hpp"
#include "map.hpp"

class MapWrapper : public Map {
    private:
        RenderAgent* agent;

        bool _load_chunk_data_json(rapidjson::Value& chunk_json, const size_t& chunk_x, const size_t& chunk_y) override {
            Map::_load_chunk_data_json(chunk_json, chunk_x, chunk_y);
            MapChunk* chunk = get_chunk(chunk_x, chunk_y);
            for (int row_index = 0; row_index < chunk_size; ++row_index) {
                if (row_index >= int(chunk_json.Size()))
                    break;
                for (int col_index = 0; col_index < chunk_size; ++col_index) {
                    if (col_index >= int(chunk_json[row_index].Size()))
                        break;
                    MapTile& tile = chunk->data[row_index][col_index];
                    for (ActorInstance* actor : tile.actors) {
                        static_cast<ActorHandlerWrapper*>((*players)[actor->owner].get()->actor_handler)->get_instance_entity(actor)->y -= 16*tile.height;
                    }
                }
            }
            return true;
        }

        bool _load_chunk_data_iff(IFF_RawChunk* chunk_data, const size_t& chunk_x, const size_t& chunk_y) override {
            Map::_load_chunk_data_iff(chunk_data, chunk_x, chunk_y);
            MapChunk* chunk = get_chunk(chunk_x, chunk_y);
            for (std::size_t y = 0; y < chunk_size; ++y) {
                for (std::size_t x = 0; x < chunk_size; ++x) {
                    MapTile& tile = chunk->data[y][x];
                    for (ActorInstance* actor : tile.actors) {
                        static_cast<ActorHandlerWrapper*>((*players)[actor->owner].get()->actor_handler)->get_instance_entity(actor)->y -= 16*tile.height;
                    }
                }
            }
            return true;
        }

        bool load_chunk_entities(const int& chunk_x, const int& chunk_y, std::vector<RenderAgentEntity>& entities) {
            MapChunk* chunk = get_chunk(chunk_x, chunk_y);
            if (!chunk){
                LOG(LogLevel::Warning, "Could not load chunk entities: chunk (%d, %d) not loaded/does not exist.", chunk_x, chunk_y);
                return false;
            }

            std::string sprite_id;
            RenderAgentEntity entity;
            int x, y;
            int actual_height_index;
            for (int row_index = 0; row_index < chunk_size; ++row_index) {
                for (int col_index = 0; col_index < chunk_size; ++col_index) {
                    MapTile& current_tile = chunk->data[row_index][col_index];

                    x = (chunk_x*chunk_size)+col_index;
                    y = (chunk_y*chunk_size)+row_index;
                    for (int height_index = 0; height_index <= current_tile.height; ++height_index) {
                        if (height_index == current_tile.height) {
                            sprite_id = current_tile.top;
                        } else {
                            sprite_id = current_tile.base;
                        }
                        if (sprite_id == "td:none")
                            continue;

                        entity = RenderAgentEntity();
                        entity.sprite = agent->get_sprite(sprite_id);
                        if (!entity.sprite) {
                            LOG(LogLevel::Warning, "Chunk (%d, %d): tile (%d, %d): could not add entity for height index %d: sprite \"%s\" does not exist.", chunk_x, chunk_y, col_index, row_index, height_index, sprite_id.c_str());
                            entity.sprite = agent->get_sprite("td:missing_tile");
                        }
                        //               |-------------------rows before--------------------| |----------this row----------|             |-this tile-|
                        entity.layer = (((((chunk_y*chunk_size)+row_index)*(cols*chunk_size))+(chunk_x*chunk_size)+col_index)*chunk_size)+height_index;

                        actual_height_index = (height_index == current_tile.height)
                            ? height_index-1
                            : height_index;

                        entity.x = (16*(x-y));
                        entity.y = (11*(y+x)-(16*actual_height_index));
                        if (entity.sprite)
                            entity.animation = SDL_rand(entity.sprite->animations.size());
                        entity.rotation = 0;
                        entity.movable = false;

                        entities.push_back(entity);
                    }
                }
            }

            return true;
        }

    public:
        bool load_chunks(const std::vector<std::tuple<Uint32, Uint32>>& chunk_positions) override {
            const int chunk_count = chunk_positions.size();
            Map::load_chunks(chunk_positions);

            // Entities //
            LOG(LogLevel::Debug, "Making Entities..");
            std::vector<std::vector<RenderAgentEntity>> entity_cache(chunk_count);
            if (SETTINGS["multithreading"].get<bool>()) {
                const int configured_threads = SETTINGS["num_threads"].get<int>();
                const size_t num_threads = (configured_threads == -1)
                    ? std::max(1u, std::thread::hardware_concurrency())
                    : (size_t)std::max(1, configured_threads);
                BS::thread_pool pool(num_threads);

                std::atomic<bool> ok{true};
                std::vector<std::future<void>> futures;
                futures.reserve(chunk_count);

                LOG(LogLevel::Debug, "Submitting tasks...");
                int i = 0;
                for (auto& [chunk_x, chunk_y] : chunk_positions) {
                    futures.emplace_back(
                        pool.submit_task([this, i, chunk_x, chunk_y, &ok, &entity_cache]() {
                            if (!ok.load(std::memory_order_relaxed)) return;
                            bool chunk_ok = this->load_chunk_entities(chunk_x, chunk_y, entity_cache[i]);
                            if (!chunk_ok) ok.store(false, std::memory_order_relaxed);
                        })
                    );
                    i++;
                }

                LOG(LogLevel::Debug, "Getting futures...");
                for (auto& future : futures) future.get();

                if (!ok.load()) {
                    for (size_t i = 0; i < entity_cache.size(); ++i)
                        entity_cache[i].clear();
                    return false;
                }
            } else {
                int i = 0;
                for (auto& [chunk_x, chunk_y] : chunk_positions) {
                    if (!load_chunk_entities(chunk_x, chunk_y, entity_cache[i]))
                        LOG(LogLevel::Warning, "Could not load chunk entities at (%d, %d).", chunk_x, chunk_y);
                    i++;
                }
            }

            if (!iff) {
                LOG(LogLevel::Debug, "Baking atlas..");
                std::vector<std::string> vector_tile_textures;
                for (auto& texture : tile_ids) {
                    if (!agent->get_sprite(texture, false))
                        vector_tile_textures.push_back(texture);
                }
                if (!agent->get_texture(atlas_name, true)) {
                    vector_tile_textures.push_back("td:tile_missing");
                    vector_tile_textures.push_back("td:top_missing");
                    vector_tile_textures.push_back("td:missing");
                    if (!agent->bake_atlas(atlas_name, vector_tile_textures))
                        LOG(LogLevel::Error, "Could not bake map atlas \"%s\"", atlas_name.c_str());
                } else {
                    for (auto& texture_id : vector_tile_textures) {
                        if (!agent->add_to_atlas(atlas_name, texture_id))
                            LOG(LogLevel::Error, "Could not add texture \"%s\" to map atlas.", texture_id.c_str());
                    }
                }
            }

            // Dimensions //
            LOG(LogLevel::Debug, "Setting dimensions of quadtrees..");
            int quadtree_tx, quadtree_ty, quadtree_w, quadtree_h;
            agent->get_dimensions(quadtree_tx, quadtree_ty, quadtree_w, quadtree_h);
            int quadtree_bx = quadtree_w+quadtree_tx;
            int quadtree_by = quadtree_h+quadtree_ty;
            for (auto& chunk_entities : entity_cache) {
                for (auto& entity : chunk_entities) {
                    quadtree_tx = std::min(quadtree_tx, entity.x);
                    quadtree_ty = std::min(quadtree_ty, entity.y);
                    quadtree_bx = std::max(quadtree_bx, entity.x+entity.sprite->animations[0].texture_rects[0].w);
                    quadtree_by = std::max(quadtree_by, entity.y+entity.sprite->animations[0].texture_rects[0].h);
                }
            }
            agent->set_dimensions(quadtree_tx, quadtree_ty, quadtree_bx-quadtree_tx, quadtree_by-quadtree_ty);
            ACTORS_RENDER_AGENT->set_dimensions(quadtree_tx, quadtree_ty-100, quadtree_bx-quadtree_tx, quadtree_by-quadtree_ty+100); // Move this to another place

            // Inserting Entities //
            LOG(LogLevel::Debug, "Inserting Entities..");
            for (std::vector<RenderAgentEntity>& chunk_entities : entity_cache) {
                for (auto& entity : chunk_entities) {
                    agent->insert_entity(entity, false);
                }
            }
            LOG(LogLevel::Debug, "Subdividing quadtree..");
            agent->trigger_subdivision();

            return true;
        }

        MapWrapper(RenderAgent* agent, const std::filesystem::path& map_path, std::vector<std::unique_ptr<Player>>& players): Map(map_path, players) {
            this->agent = agent;

            LOG(LogLevel::Debug, "Baking atlas..");
            std::vector<std::string> atlas_tile_ids = tile_ids;
            auto it = std::find(atlas_tile_ids.begin(), atlas_tile_ids.end(), "td:none");
            if (it != atlas_tile_ids.end())
                atlas_tile_ids.erase(it);
            atlas_tile_ids.push_back("td:tile_missing");
            atlas_tile_ids.push_back("td:top_missing");
            atlas_tile_ids.push_back("td:missing");
            if (!agent->bake_atlas(atlas_name, atlas_tile_ids))
                LOG(LogLevel::Error, "Could not bake map atlas \"%s\"", atlas_name.c_str());
        }
};