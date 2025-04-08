#include "SaveLoadSystem.hpp"
#include "tinyECS/registry.hpp"
#include <cstdlib>
#include <fstream>
#include <json.hpp>
#include <string>
#ifdef _WIN32
#include <direct.h>
#include <io.h>
#else
#include <sys/stat.h>
#endif
#include <iostream>

using json = nlohmann::json;

std::string SaveLoadSystem::getSaveFilePath()
{
	// PROJECT_SOURCE_DIR is defined by CMake
	std::string dir = std::string(PROJECT_SOURCE_DIR) + "/save";
#ifdef _WIN32
	if (_access(dir.c_str(), 0) != 0) {
		_mkdir(dir.c_str());
	}
#else
	struct stat info;
	if (stat(dir.c_str(), &info) != 0) {
		mkdir(dir.c_str(), 0755);
	}
#endif
	return dir + "/savegame.json";
}

bool SaveLoadSystem::saveState(const std::string& /*filename*/, const WorldSystem& world)
{
	json j;

	// WorldSystem state
	j["points"] = world.points;
	j["levelIndex"] = world.levelIndex;
	j["cameraPos"] = { world.cameraPos.x, world.cameraPos.y };
	j["zoom"] = world.zoom;
	j["keyCounter"] = world.keyCounter;
	j["fireCountTimer"] = world.fireCountTimer;
	j["fireDamageTimer"] = world.fireDamageTimer;
	j["level"] = WorldSystem::level;
	j["biome"] = WorldSystem::biome;
	j["fire_count"] = WorldSystem::fire_count;
	j["playerPosCyberpunk"]
		= { WorldSystem::playerPosCyberpunk.x, WorldSystem::playerPosCyberpunk.y };
	j["playerPosOcean"] = { WorldSystem::playerPosOcean.x, WorldSystem::playerPosOcean.y };
	j["playerPosDesert"] = { WorldSystem::playerPosDesert.x, WorldSystem::playerPosDesert.y };
	j["loadedSave"] = world.loadedSave;
	j["isGameOver"] = world.isGameOver;
	j["biomes"] = WorldSystem::biomes;
	j["spawnTimer"] = world.spawnTimer;
	j["accumulated_ms"] = world.accumulated_ms; // Save accumulated_ms for FPS
	j["showIntroScreen"] = WorldSystem::showIntroScreen;
    j["showCharacterSelectScreen"] = WorldSystem::showCharacterSelectScreen;
	

	j["env_positions"] = json::array();
	for (const auto& pos : world.env_positions)
		j["env_positions"].push_back({ pos.x, pos.y });

	j["env_sizes"] = json::array();
	for (const auto& size : world.env_sizes)
		j["env_sizes"].push_back({ size.x, size.y });

	// Entity ID counter
	j["entity_id_counter"] = Entity::id_count;

	// Save tutorial state and tutorial progress (WorldSystem::tutorial is static)
	j["tutorial"] = WorldSystem::tutorial;
	j["part"] = world.part;

	// Motion component
	j["motions"] = json::array();
	for (size_t i = 0; i < registry.motions.entities.size(); i++) {
		json m;
		m["entity"] = (unsigned int)registry.motions.entities[i];
		const Motion& motion = registry.motions.components[i];
		m["position"] = { motion.position.x, motion.position.y };
		m["velocity"] = { motion.velocity.x, motion.velocity.y };
		m["angle"] = motion.angle;
		m["scale"] = { motion.scale.x, motion.scale.y };
		j["motions"].push_back(m);
	}

	// Player component
	j["players"] = json::array();
	for (size_t i = 0; i < registry.players.entities.size(); i++) {
		json p;
		p["entity"] = (unsigned int)registry.players.entities[i];
		const Player& player = registry.players.components[i];
		p["health"] = player.health;
		p["gender"] = player.gender;
		p["weapon"] = player.weapon;
		p["on_ground"] = player.on_ground;
		p["jump_timer"] = player.jump_timer;
		p["invincibility_timer"] = player.invincibility_timer;
		p["visible"] = player.visible;
		p["ammo"] = player.ammo;
		p["item_timer"] = player.item_timer;
		p["curr_effect"] = static_cast<int>(player.curr_effect);
		p["attackDamage"] = player.attackDamage;
		p["curr_speed"] = player.curr_speed;
		p["reloadCooldown"] = player.reloadCooldown;
		j["players"].push_back(p);
	}

	// Enemy component
	j["enemies"] = json::array();
	for (size_t i = 0; i < registry.enemies.entities.size(); i++) {
		json e;
		e["entity"] = (unsigned int)registry.enemies.entities[i];
		const Enemy& enemy = registry.enemies.components[i];
		e["range"] = enemy.range;
		e["timer_ms"] = enemy.timer_ms;
		e["health"] = enemy.health;
		e["shoot_timer"] = enemy.shoot_timer;
		e["has_tracking"] = enemy.has_tracking;
		e["type"] = static_cast<int>(enemy.type);
		e["state"] = static_cast<int>(enemy.state);
		e["is_boss"] = enemy.is_boss;
		e["biome"] = enemy.biome; // Save the enemy's biome
		j["enemies"].push_back(e);
	}

	// Projectile component
	j["projectiles"] = json::array();
	for (size_t i = 0; i < registry.projectiles.entities.size(); i++) {
		json proj;
		proj["entity"] = (unsigned int)registry.projectiles.entities[i];
		const Projectile& projectile = registry.projectiles.components[i];
		proj["damage"] = projectile.damage;
		proj["shotBy"] = projectile.shotBy;
		proj["has_tracking"] = projectile.has_tracking;
		j["projectiles"].push_back(proj);
	}

	// Animation component
	j["animations"] = json::array();
	for (size_t i = 0; i < registry.animations.entities.size(); i++) {
		json a;
		a["entity"] = (unsigned int)registry.animations.entities[i];
		const Animation& anim = registry.animations.components[i];
		a["acc"] = anim.acc;
		a["frame"] = anim.frame;
		a["type"] = static_cast<int>(anim.type);
		j["animations"].push_back(a);
	}

	// Item component
	j["items"] = json::array();
	for (size_t i = 0; i < registry.items.entities.size(); i++) {
		json it;
		it["entity"] = (unsigned int)registry.items.entities[i];
		const Item& item = registry.items.components[i];
		it["y_pos"] = item.y_pos;
		it["loop_duration_sec"] = item.loop_duration_sec;
		it["effect"] = static_cast<int>(item.effect);
		j["items"].push_back(it);
	}

	// ScreenState component
	j["screenStates"] = json::array();
	for (size_t i = 0; i < registry.screenStates.entities.size(); i++) {
		json s;
		s["entity"] = (unsigned int)registry.screenStates.entities[i];
		const ScreenState& state = registry.screenStates.components[i];
		s["darken_screen_factor"] = state.darken_screen_factor;
		s["showGameClear"] = state.showGameClear;
		j["screenStates"].push_back(s);
	}

	// TextBox component
	j["textBox"] = json::array();
	for (size_t i = 0; i < registry.textBox.entities.size(); i++) {
		json t;
		t["entity"] = (unsigned int)registry.textBox.entities[i];
		const TextBox& tb = registry.textBox.components[i];
		t["pos"] = { tb.pos.x, tb.pos.y };
		j["textBox"].push_back(t);
	}

	// Boss component (empty struct, only entity ID is saved)
	j["bosses"] = json::array();
	for (size_t i = 0; i < registry.bosses.entities.size(); i++) {
		json b;
		b["entity"] = (unsigned int)registry.bosses.entities[i];
		j["bosses"].push_back(b);
	}

	// Environment component
	j["environments"] = json::array();
	for (size_t i = 0; i < registry.environments.entities.size(); i++) {
		json env;
		env["entity"] = (unsigned int)registry.environments.entities[i];
		j["environments"].push_back(env);
	}

	// GoalDoor component
	j["goalDoors"] = json::array();
	for (size_t i = 0; i < registry.goalDoors.entities.size(); i++) {
		json door;
		door["entity"] = (unsigned int)registry.goalDoors.entities[i];
		j["goalDoors"].push_back(door);
	}

	// Bubble component
	j["bubbles"] = json::array();
	for (size_t i = 0; i < registry.bubbles.entities.size(); i++) {
		json bubble;
		bubble["entity"] = (unsigned int)registry.bubbles.entities[i];
		const Bubble& b = registry.bubbles.components[i];
		bubble["lifetime"] = b.lifetime;
		j["bubbles"].push_back(bubble);
	}

	// Background component
	j["backgrounds"] = json::array();
	for (size_t i = 0; i < registry.background.entities.size(); i++) {
		json bg;
		bg["entity"] = (unsigned int)registry.background.entities[i];
		j["backgrounds"].push_back(bg);
	}

	// Saving RenderRequest component
	j["renderRequests"] = json::array();
	for (size_t i = 0; i < registry.renderRequests.entities.size(); i++) {
		json r;
		r["entity"] = (unsigned int)registry.renderRequests.entities[i];
		const RenderRequest& req = registry.renderRequests.components[i];
		r["used_texture"] = static_cast<int>(req.used_texture);
		r["used_effect"] = static_cast<int>(req.used_effect);
		r["used_geometry"] = static_cast<int>(req.used_geometry);
		j["renderRequests"].push_back(r);
	}

	std::ofstream out(getSaveFilePath());
	if (!out.is_open())
		return false;
	out << j.dump(4);
	return true;
}

bool SaveLoadSystem::loadState(const std::string& /*filename*/, WorldSystem& world)
{
	std::ifstream in(getSaveFilePath());
	if (!in.is_open())
		return false;
	json j;
	in >> j;

	// Restore WorldSystem state
	world.points = j["points"].get<unsigned int>();
	world.levelIndex = j["levelIndex"].get<unsigned int>();
	{
		auto cam = j["cameraPos"];
		world.cameraPos = vec2(cam[0].get<float>(), cam[1].get<float>());
	}
	world.zoom = j["zoom"].get<float>();
	world.keyCounter = j["keyCounter"].get<unsigned int>();
	world.fireCountTimer = j["fireCountTimer"].get<float>();
	world.fireDamageTimer = j["fireDamageTimer"].get<float>();
	WorldSystem::level = j["level"].get<int>();
	WorldSystem::biome = j["biome"].get<std::string>();
	WorldSystem::fire_count = j["fire_count"].get<int>();
	world.isGameOver = j["isGameOver"].get<bool>();
	world.spawnTimer = j["spawnTimer"].get<float>();
	world.accumulated_ms = j["accumulated_ms"].get<float>(); // Load accumulated_ms for FPS
	WorldSystem::showIntroScreen = j["showIntroScreen"].get<bool>();
    WorldSystem::showCharacterSelectScreen = j["showCharacterSelectScreen"].get<bool>();

	// Restore biomes array
	WorldSystem::biomes.clear();
	for (const auto& biome : j["biomes"])
		WorldSystem::biomes.push_back(biome.get<std::string>());

	{
		auto pos = j["playerPosCyberpunk"];
		WorldSystem::playerPosCyberpunk = vec2(pos[0].get<float>(), pos[1].get<float>());
	}
	{
		auto pos = j["playerPosOcean"];
		WorldSystem::playerPosOcean = vec2(pos[0].get<float>(), pos[1].get<float>());
	}
	{
		auto pos = j["playerPosDesert"];
		WorldSystem::playerPosDesert = vec2(pos[0].get<float>(), pos[1].get<float>());
	}

	world.env_positions.clear();
	for (const auto& pos : j["env_positions"])
		world.env_positions.push_back(vec2(pos[0].get<float>(), pos[1].get<float>()));

	world.env_sizes.clear();
	for (const auto& size : j["env_sizes"])
		world.env_sizes.push_back(vec2(size[0].get<float>(), size[1].get<float>()));

	// Restore entity ID counter
	Entity::id_count = j["entity_id_counter"].get<unsigned int>();

	// Restore tutorial and part
	WorldSystem::tutorial = j["tutorial"].get<bool>();
	world.part = j["part"].get<int>();

	// Clear current registry
	registry.clear_all_components();

	// Restore Motion component
	for (auto& m : j["motions"]) {
		Entity e;
		e.m_id = m["entity"].get<unsigned int>(); // friend so can access directly
		Motion motion;
		auto pos = m["position"];
		motion.position = vec2(pos[0].get<float>(), pos[1].get<float>());
		auto vel = m["velocity"];
		motion.velocity = vec2(vel[0].get<float>(), vel[1].get<float>());
		motion.angle = m["angle"].get<float>();
		auto scl = m["scale"];
		motion.scale = vec2(scl[0].get<float>(), scl[1].get<float>());
		registry.motions.insert(e, motion);
	}

	// Restore Player component
	for (auto& p : j["players"]) {
		Entity e;
		e.m_id = p["entity"].get<unsigned int>();
		Player player;
		player.health = p["health"].get<float>();
		player.gender = p["gender"].get<int>();
		player.weapon = p["weapon"].get<int>();
		player.on_ground = p["on_ground"].get<bool>();
		player.jump_timer = p["jump_timer"].get<float>();
		player.invincibility_timer = p["invincibility_timer"].get<float>();
		player.visible = p["visible"].get<bool>();
		player.ammo = p["ammo"].get<int>();
		player.item_timer = p["item_timer"].get<float>();
		player.curr_effect = static_cast<ITEM_EFFECT>(p["curr_effect"].get<int>());
		player.attackDamage = p["attackDamage"].get<int>();
		player.curr_speed = p["curr_speed"].get<float>();
		player.reloadCooldown = p["reloadCooldown"].get<float>();
		registry.players.insert(e, player);
	}

	// Restore Enemy component
	for (auto& e_json : j["enemies"]) {
		Entity e;
		e.m_id = e_json["entity"].get<unsigned int>();
		Enemy enemy;
		enemy.range = e_json["range"].get<float>();
		enemy.timer_ms = e_json["timer_ms"].get<int>();
		enemy.health = e_json["health"].get<float>();
		enemy.shoot_timer = e_json["shoot_timer"].get<float>();
		enemy.has_tracking = e_json["has_tracking"].get<bool>();
		enemy.type = static_cast<ENEMY_TYPE>(e_json["type"].get<int>());
		enemy.state = static_cast<EnemyState>(e_json["state"].get<int>());
		enemy.is_boss = e_json["is_boss"].get<bool>();
		enemy.biome = e_json["biome"].get<std::string>(); // Load the enemy's biome
		registry.enemies.insert(e, enemy);
	}

	// Restore Projectile component
	for (auto& proj_json : j["projectiles"]) {
		Entity e;
		e.m_id = proj_json["entity"].get<unsigned int>();
		Projectile proj;
		proj.damage = proj_json["damage"].get<int>();
		proj.shotBy = proj_json["shotBy"].get<int>();
		proj.has_tracking = proj_json["has_tracking"].get<bool>();
		registry.projectiles.insert(e, proj);
	}

	// Restore Animation component
	for (auto& a_json : j["animations"]) {
		Entity e;
		e.m_id = a_json["entity"].get<unsigned int>();
		Animation anim;
		anim.acc = a_json["acc"].get<float>();
		anim.frame = a_json["frame"].get<int>();
		anim.type = static_cast<TEXTURE_ASSET_ID>(a_json["type"].get<int>());
		registry.animations.insert(e, anim);
	}

	// Restore Item component
	for (auto& it_json : j["items"]) {
		Entity e;
		e.m_id = it_json["entity"].get<unsigned int>();
		Item item;
		item.y_pos = it_json["y_pos"].get<float>();
		item.loop_duration_sec = it_json["loop_duration_sec"].get<float>();
		item.effect = static_cast<ITEM_EFFECT>(it_json["effect"].get<int>());
		registry.items.insert(e, item);
	}

	// Restore ScreenState component
	for (auto& s_json : j["screenStates"]) {
		Entity e;
		e.m_id = s_json["entity"].get<unsigned int>();
		ScreenState state;
		state.darken_screen_factor = s_json["darken_screen_factor"].get<float>();
		state.showGameClear = s_json["showGameClear"].get<bool>();
		registry.screenStates.insert(e, state);
	}

	// Restore TextBox component
	for (auto& t_json : j["textBox"]) {
		Entity e;
		e.m_id = t_json["entity"].get<unsigned int>();
		TextBox tb;
		auto pos = t_json["pos"];
		tb.pos = vec2(pos[0].get<float>(), pos[1].get<float>());
		registry.textBox.insert(e, tb);
	}

	// Restore Boss component
	for (auto& b_json : j["bosses"]) {
		Entity e;
		e.m_id = b_json["entity"].get<unsigned int>();
		Boss boss;
		registry.bosses.insert(e, boss);
	}

	// Restore Environment component
	for (auto& env_json : j["environments"]) {
		Entity e;
		e.m_id = env_json["entity"].get<unsigned int>();
		Environment env;
		registry.environments.insert(e, env);
	}

	// Restore GoalDoor component
	for (auto& door_json : j["goalDoors"]) {
		Entity e;
		e.m_id = door_json["entity"].get<unsigned int>();
		GoalDoor door;
		registry.goalDoors.insert(e, door);
	}

	// Restore Bubble component
	for (auto& bubble_json : j["bubbles"]) {
		Entity e;
		e.m_id = bubble_json["entity"].get<unsigned int>();
		Bubble bubble;
		bubble.lifetime = bubble_json["lifetime"].get<float>();
		registry.bubbles.insert(e, bubble);
	}

	// Restore Background component
	for (auto& bg_json : j["backgrounds"]) {
		Entity e;
		e.m_id = bg_json["entity"].get<unsigned int>();
		Background bg;
		registry.background.insert(e, bg);
	}

	// Restore RenderRequest component
	for (auto& r_json : j["renderRequests"]) {
		Entity e;
		e.m_id = r_json["entity"].get<unsigned int>();
		RenderRequest req;
		req.used_texture = static_cast<TEXTURE_ASSET_ID>(r_json["used_texture"].get<int>());
		req.used_effect = static_cast<EFFECT_ASSET_ID>(r_json["used_effect"].get<int>());
		req.used_geometry = static_cast<GEOMETRY_BUFFER_ID>(r_json["used_geometry"].get<int>());
		registry.renderRequests.insert(e, req);
	}

	world.loadedSave = true;

	return true;
}
