CoopDefense = {};

Script.LoadScript("scripts/coop/coopdefenseconfig.lua", 1, 1);
local config = CoopDefenseConfig;
local soldierModel = "objects/characters/human/asian/nk_soldier/nk_soldier_jungle_cover_light_01.cdf";
local profiles = {
	rifle = { pack = "NK_Rifle", character = "Cover2", sight = 100 },
	law = { pack = "Defense_LAW", character = "Cover2", sight = 120 },
	sniper = { pack = "Asian_Sniper", character = "Sniper", sight = 220 },
	gauss = { pack = "Asian_Gauss", character = "Sniper", sight = 220 },
	suit = { pack = "NK_Hurricane", character = "SuitHurricane", sight = 160,
		model = "objects/characters/human/asian/nanosuit/nanosuit_asian.cdf" },
};
local vehicles = {
	jeep = { class = "Asian_ltv", seats = 3, sight = 180, transport = true, gunner = 2 },
	truck = { class = "Asian_truck", seats = 4, sight = 180, transport = true, gunner = 2 },
	tank = { class = "Asian_tank", seats = 2, sight = 1000 },
	heli = { class = "Asian_helicopter", seats = 2, sight = 300, air = true },
};

function CoopDefense.Outpost()
	local school = System.GetEntityByName("DefenseSchoolOutpost");
	if (school) then return school, "school"; end
	return System.GetEntityByName("DefenseTankOutpost"), "tank";
end

function CoopDefense.SchoolSpawn(rules, player, spawn)
	local pos = spawn:GetWorldPos();
	if (player.id ~= g_localActorId) then
		local offsets = { {-1.05, 0.05}, {-0.2, 1.1}, {-1.35, 1.1} };
		rules.coopSchoolSpawnSlots = rules.coopSchoolSpawnSlots or {};
		local slot = rules.coopSchoolSpawnSlots[player.id];
		if (not slot) then
			slot = (rules.coopSchoolLastSlot or 0) % #offsets + 1;
			rules.coopSchoolLastSlot = slot;
			rules.coopSchoolSpawnSlots[player.id] = slot;
		end
		pos = { x = pos.x + offsets[slot][1], y = pos.y + offsets[slot][2], z = pos.z };
	end
	return pos, spawn:GetAngles(), true;
end

local function announce(rules, key, wave)
	rules.game:SendTextMessage(TextMessageCenter, "@coop_defense_"..key, TextMessageToAll, -1, wave);
end

local function distance2(a, b)
	return (a.x - b.x)^2 + (a.y - b.y)^2;
end

local function distance3(a, b)
	return distance2(a, b) + (a.z - b.z)^2;
end

local function markers(prefix, limit)
	local points = {};
	for i = 1, limit do
		local entity = System.GetEntityByName(prefix..i);
		if (entity) then points[#points + 1] = entity:GetWorldPos(); end
	end
	return points;
end

local function ground(x, y, offset)
	local p = { x = x, y = y, z = 0 };
	p.z = System.GetTerrainElevation(p) + offset;
	return p;
end

local function direction(from, to)
	local length = math.sqrt(distance2(from, to));
	if (length < 0.01) then return { x = 0, y = 1, z = 0 }; end
	return { x = (to.x - from.x) / length, y = (to.y - from.y) / length, z = 0 };
end

function CoopDefense.EquipPlayer(player)
	local reserve = player.ammoCapacity and player.ammoCapacity.bullet or CoopConfig.AMMO_CAPACITY.bullet;
	player.actor:CoopEquipDefense(reserve, true);
end

local function plan(state)
	if (state.test) then
		return 7, { "sniper", "law", "gauss", "suit" }, { "jeep", "truck", "tank", "heli" };
	end
	local points, slots = state.budget, config.maxEnemies;
	local reserve = config.minInfantry * config.cost.rifle;
	local affordable = {};
	for _, kind in ipairs(config.vehicleOrder) do
		if (state.wave >= config.firstVehicleWave and points >= config.unlockAt[kind] and points - config.cost[kind] >= reserve
			and slots >= config.minInfantry + vehicles[kind].seats) then
			affordable[#affordable + 1] = kind;
		end
	end
	local support = {};
	if (#affordable > 0) then
		local kind = affordable[(state.wave - 1) % #affordable + 1];
		support[1] = kind;
		points, slots = points - config.cost[kind], slots - vehicles[kind].seats;
	end
	local types = {};
	for _, kind in ipairs(config.specialistOrder) do
		if (state.budget >= config.unlockAt[kind] and points - config.cost[kind] >= reserve and slots > config.minInfantry) then
			types[#types + 1] = kind;
			points, slots = points - config.cost[kind], slots - 1;
		end
	end
	return #types + math.min(slots, math.floor(points / config.cost.rifle)), types, support;
end

local function spawn(state, class, kind, position, direction, properties, instance)
	state.serial = state.serial + 1;
	local name = string.format("Defense_%s_%d_%d", kind, state.wave, state.serial);
	local entity = System.SpawnEntity({ class = class, name = name, position = position,
		orientation = direction, properties = properties, propertiesInstance = instance });
	if (not entity) then
		System.LogAlways("[Defense] could not spawn "..name);
	end
	return entity;
end

local function spawnSoldier(rules, state, kind, position, direction, group)
	local profile = profiles[kind];
	local props = {
		fileModel = profile.model or soldierModel, bNanoSuit = profile.model and 1 or 0,
		species = 1, bSpeciesHostility = 1, equip_EquipmentPack = profile.pack, bGunReady = 1,
		aicharacter_character = profile.character, Perception = { sightrange = profile.sight },
	};
	local instance = { groupid = group,
		bAutoDisable = 0, aibehavior_behaviour = "Job_StandIdle" };
	local soldier = spawn(state, "Grunt", kind, position, direction, props, instance);
	if (soldier) then
		rules.game:CoopWakeDefenseUnit(soldier.id, 0);
		soldier:HolsterItem(false);
		soldier:SelectPrimaryWeapon();
		state.soldiers[#state.soldiers + 1] = soldier.id;
	end
	return soldier;
end

local function spawnVehicle(rules, state, kind)
	local spec = vehicles[kind];
	local route = state.routes[kind];
	local origin = route[1];
	local pos = spec.air and origin or ground(origin.x, origin.y, 0.7);
	local dir = direction(pos, route[2] or state.outpost);
	local entity = spawn(state, spec.class, kind, pos, dir,
		{ Perception = { sightrange = spec.sight } });
	if (not entity) then return; end

	local unit = { id = entity.id, spec = spec, crew = {}, route = route, leg = 2,
		deployment = _time + config.transportTimeout, cover = state.dropPoints[kind] };
	state.vehicles[#state.vehicles + 1] = unit;
	local group = 610 + #state.vehicles;
	for seat = 1, spec.seats do
		local crewPos = ground(pos.x + 2, pos.y + seat * 1.5, 0.2);
		local crew = spawnSoldier(rules, state, "rifle", crewPos, dir, group);
		if (crew) then
			entity.vehicle:EnterVehicle(crew.id, seat, false);
			unit.crew[seat] = crew.id;
			if (kind == "tank") then
				AI.ChangeParameter(crew.id, AIPARAM_SIGHTRANGE, spec.sight);
			end
		end
	end
	if (unit.crew[1] and entity.AIDriver) then entity:AIDriver(spec.transport and 0 or 1); end
	local sight = rules.game:CoopWakeDefenseUnit(entity.id, spec.sight);
	local driver = unit.crew[1] and System.GetEntity(unit.crew[1]);
	System.LogAlways(string.format("[Defense] %s: %d m from outpost, %d seats, driver=%s, sight=%s", entity:GetName(),
		math.sqrt(distance2(pos, state.outpost)), spec.seats,
		tostring(driver and driver.actor:GetLinkedVehicleId() == entity.id), tostring(sight)));
end

local function beginWave(rules, state)
	state.wave = state.wave + 1;
	rules.coopDefenseClearedWaves = -1;
	state.active = true;
	state.startedAt = _time;
	local count, types, support = plan(state);
	local approaches = state.approaches;
	local queue = {};
	local lanes = state.schoolTarget and #approaches or math.min(2 + state.wave % 2, #approaches);
	-- At the school, place the later rows toward the entrances, clear of the outer walls.
	local spacing = state.schoolTarget and -0.55 or 1.5;
	for i = 1, count do
		local index = ((i - 1) % lanes + state.wave - 1) % #approaches + 1;
		local approach = approaches[index];
		local lane = approach[1];
		local dir = direction(lane, state.outpost);
		local row = math.floor((i - 1) / lanes);
		local lateral = (row % 2 == 0 and 1 or -1) * row * spacing;
		local pos = ground(lane.x - dir.x * row * spacing - dir.y * lateral,
			lane.y - dir.y * row * spacing + dir.x * lateral, 0.25);
		local kind = types[i] or "rifle";
		local route = approach;
		if ((kind == "sniper" or kind == "gauss") and #state.sniperPoints > 0) then
			pos = state.sniperPoints[(state.wave + i - 2) % #state.sniperPoints + 1];
			dir = direction(pos, state.outpost);
			route = nil;
		end
		queue[#queue + 1] = { kind = kind, pos = pos, dir = dir, group = 600 + index, route = route };
	end
	for _, kind in ipairs(support) do queue[#queue + 1] = { kind = kind }; end
	state.spawnQueue, state.spawnIndex, state.nextSpawnAt = queue, 1, _time;
	announce(rules, "wave", state.wave);
	System.LogAlways(string.format("[Defense] wave %d: %d points, %d infantry, %d vehicles", state.wave, state.budget, count, #support));
end

function CoopDefense.SpawnPending(rules)
	local state = rules.coopDefense;
	if (not state or not state.spawnQueue or _time < state.nextSpawnAt) then return; end
	local entry = state.spawnQueue[state.spawnIndex];
	if (entry.pos) then
		local soldier = spawnSoldier(rules, state, entry.kind, entry.pos, entry.dir, entry.group);
		if (soldier and entry.route) then state.orders[soldier.id] = { path = entry.route, leg = 2 }; end
	else
		spawnVehicle(rules, state, entry.kind);
	end
	state.spawnIndex = state.spawnIndex + 1;
	state.nextSpawnAt = _time + config.spawnInterval;
	if (state.spawnIndex > #state.spawnQueue) then state.spawnQueue = nil; end
end

local function nearest(entity, players)
	local here = entity:GetWorldPos();
	local best, range;
	for _, target in ipairs(players) do
		local d = distance2(here, target.pos);
		if (not range or d < range) then best, range = target, d; end
	end
	return best, range;
end

local function move(entity, position, pipe)
	AI.SetRefPointPosition(entity.id, position);
	entity:SelectPipe(0, pipe);
end

local function advanceSoldier(soldier, players, state)
	local order = state.orders[soldier.id];
	local target = nearest(soldier, players);
	local attention = AI.GetAttentionTargetEntity(soldier.id);
	local pos = soldier:GetWorldPos();
	local waypoint = order and order.path[order.leg];
	local schoolRoute = order and state.schoolTarget;
	if (attention and target and distance3(pos, target.pos) < (schoolRoute and 6 or 16)^2 and
		(not schoolRoute or math.abs(pos.z - target.pos.z) < 1.4)) then return; end
	local arrival = schoolRoute and 1.8 or 4;
	while (waypoint and math.abs(pos.z - waypoint.z) < 1.8 and distance2(pos, waypoint) < arrival^2) do
		order.leg = order.leg + 1;
		order.nextOrder = nil;
		waypoint = order.path[order.leg];
	end
	local destination = waypoint or (order and state.schoolTarget) or (target and target.pos);
	if (schoolRoute and order.nextOrder and order.lastOrderPos and distance3(pos, order.lastOrderPos) > 0.4^2) then
		order.lastOrderPos = pos;
		order.nextOrder = _time + 5;
	end
	if (destination and distance3(pos, destination) > (schoolRoute and 1 or 3)^2 and
		((order and _time >= (order.nextOrder or 0)) or (not order and not attention))) then
		local pipe = "coop_defense_infantry";
		if (schoolRoute) then
			-- Selecting the same active pipe can leave the previous path in use.
			pipe = order.usedSchoolPipe and "coop_defense_school_retry" or "coop_defense_school";
			order.usedSchoolPipe = not order.usedSchoolPipe;
		end
		move(soldier, destination, pipe);
		if (order) then
			order.nextOrder = _time + (schoolRoute and 5 or 3);
			order.lastOrderPos = pos;
		end
	end
end

local function occupiedByPlayer(entity)
	for _, seat in pairs(entity.Seats or {}) do
		local actor = seat.passengerId and System.GetEntity(seat.passengerId);
		if (actor and actor.actor and actor.actor:IsPlayer()) then return true; end
	end
	return false;
end

local function updateTransport(rules, state, unit, entity, driving)
	local pos = entity:GetWorldPos();
	if (not driving) then
		for seat, id in pairs(unit.crew) do
			if (seat ~= unit.spec.gunner) then entity.vehicle:ExitVehicle(id); end
		end
		unit.parked = true;
		return;
	end
	if (unit.supportUntil and _time < unit.supportUntil) then
		rules.game:CoopDriveDefenseVehicle(entity.id, pos, 0);
		return;
	elseif (unit.supportUntil) then
		unit.supportUntil = nil;
		unit.retreating = true;
		unit.leg = #unit.route - 1;
		unit.deployment = _time + config.transportTimeout;
	end
	if (_time >= unit.deployment) then
		unit.retreating = true;
		unit.leg = 0;
	end
	local waypoint = unit.route[unit.leg];
	if (waypoint and distance2(pos, waypoint) > (unit.leg == #unit.route and 4 or 8)^2) then
		rules.game:CoopDriveDefenseVehicle(entity.id, waypoint, 8);
		return;
	end
	if (unit.retreating) then
		unit.leg = unit.leg - 1;
		if (unit.leg >= 1) then return; end
		if (occupiedByPlayer(entity)) then unit.parked = true; return; end
		for _, id in pairs(unit.crew) do
			if (System.GetEntity(id)) then System.RemoveEntity(id); end
		end
		System.RemoveEntity(entity.id);
		System.LogAlways("[Defense] transport withdrew");
		return;
	end
	unit.leg = unit.leg + 1;
	if (unit.route[unit.leg]) then return; end
	unit.supportUntil = _time + config.transportSupport;
	rules.game:CoopDriveDefenseVehicle(entity.id, pos, 0);
	for seat, id in pairs(unit.crew) do
		if (seat ~= 1 and seat ~= unit.spec.gunner) then
			entity.vehicle:ExitVehicle(id);
			unit.crew[seat] = nil;
			local rally = unit.cover or state.schoolTarget or state.outpost;
			state.orders[id] = { path = { rally }, leg = 1 };
		end
	end
	System.LogAlways("[Defense] "..entity:GetName().." unloaded passengers; driver and gunner stay aboard");
end

local function updateVehicle(rules, state, unit, players)
	local entity = System.GetEntity(unit.id);
	if (not entity) then return; end
	if (entity.vehicle:IsDestroyed()) then
		for seat, id in pairs(unit.crew) do
			local crew = System.GetEntity(id);
			if (crew and not crew:IsDead()) then entity.vehicle:ExitVehicle(id); end
			unit.crew[seat] = nil;
		end
		return;
	end
	local spec = unit.spec;
	local driver = unit.crew[1] and System.GetEntity(unit.crew[1]);
	local driving = driver and not driver:IsDead() and driver.actor:GetLinkedVehicleId() == entity.id;
	if (spec.air) then
		local target, range = nearest(entity, players);
		if (target and driving and range > 60^2 and not AI.GetAttentionTargetEntity(entity.id)) then
			move(entity, ground(target.pos.x, target.pos.y, 42), "coop_defense_air");
		end
		return;
	end
	if (unit.parked) then return; end
	if (spec.transport) then
		updateTransport(rules, state, unit, entity, driving);
		return;
	end
	local waypoint = unit.route[unit.leg];
	if (waypoint and driving and _time < unit.deployment) then
		local radius = unit.route[unit.leg + 1] and 8 or 5;
		if (distance2(entity:GetWorldPos(), waypoint) > radius^2) then
			move(entity, waypoint, "coop_defense_ground");
			return;
		end
		unit.leg = unit.leg + 1;
		System.LogAlways(string.format("[Defense] %s reached route point %d", entity:GetName(), unit.leg - 1));
		if (unit.route[unit.leg]) then return; end
	end
	unit.parked = true;
	rules.game:CoopParkDefenseVehicle(entity.id);
	if (not driving) then
		for _, id in pairs(unit.crew) do entity.vehicle:ExitVehicle(id); end
		unit.crew = {};
	end
	local reason = not driving and "driver lost" or _time >= unit.deployment and "route timed out" or "arrived";
	System.LogAlways("[Defense] "..entity:GetName().." holding position ("..reason..")");
end

local function cleanup(state)
	for _, unit in ipairs(state.vehicles) do
		local entity = System.GetEntity(unit.id);
		if (entity and not occupiedByPlayer(entity)) then System.RemoveEntity(unit.id); end
	end
	for _, id in ipairs(state.soldiers) do
		if (System.GetEntity(id)) then System.RemoveEntity(id); end
	end
	state.soldiers = {};
	state.vehicles = {};
	state.orders = {};
end

function CoopDefense.Reset(rules, cleared, points)
	local spawn, layout = CoopDefense.Outpost();
	local approaches = {};
	local objective = System.GetEntityByName("DefenseScientist");
	local target = System.GetEntityByName("DefenseSchoolTarget") or objective;
	for i = 1, 16 do
		local tag = System.GetEntityByName("DefenseApproach"..i);
		if (tag) then
			local route = { tag:GetWorldPos() };
			for _, pos in ipairs(markers("DefenseApproach"..i.."_", 16)) do route[#route + 1] = pos; end
			approaches[#approaches + 1] = route;
		end
	end
	if (#approaches == 0) then
		System.LogAlways("[Defense] No DefenseApproach markers: waves disabled");
		return;
	end
	local routes, drops = {}, {};
	for kind, spec in pairs(vehicles) do
		local route = markers("DefenseRoute_"..kind.."_", 16);
		if (#route < (spec.air and 1 or 2)) then
			route = {};
			for _, pos in ipairs(config.layouts[layout][kind]) do
				route[#route + 1] = ground(pos[1], pos[2], spec.air and 60 or 0.7);
			end
		end
		local drop = System.GetEntityByName("DefenseDrop_"..kind);
		routes[kind] = route;
		drops[kind] = drop and drop:GetWorldPos();
	end
	local budget = math.min(config.maxPoints, points or (config.startPoints + cleared * config.pointsPerWave));
	rules.coopDefenseClearedWaves = cleared;
	rules.coopDefenseBudget = budget;
	rules.coopDefense = { wave = cleared, budget = budget, serial = 0, nextWaveAt = _time + config.preparation,
		soldiers = {}, vehicles = {}, orders = {},
		outpost = spawn:GetWorldPos(), approaches = approaches, routes = routes, dropPoints = drops,
		sniperPoints = markers("DefenseSniper", 16), schoolTarget = target and target:GetWorldPos(),
		objective = objective and objective:GetWorldPos(),
		test = tonumber(System.GetCVar("coop_defense_test")) == 1 };
	for _, tuning in ipairs({ { "infantry", 3 }, { "school", 0.8 }, { "school_retry", 0.8 }, { "ground", 6 }, { "air", 35 } }) do
		local pipe = "coop_defense_"..tuning[1];
		AI.CreateGoalPipe(pipe);
		AI.PushGoal(pipe, "run", 0, 1);
		AI.PushGoal(pipe, "locate", 0, "refpoint");
		AI.PushGoal(pipe, "approach", 1, tuning[2], AILASTOPRES_USE + AI_REQUEST_PARTIAL_PATH);
	end
	if (objective) then announce(rules, "protect", 0); end
end

function CoopDefense.Retry(rules, restartFromFirst)
	local state = rules.coopDefense;
	cleanup(state);
	local cleared = restartFromFirst and 0 or (state.active and state.wave - 1 or state.wave);
	local points = not restartFromFirst and state.budget or nil;
	CoopDefense.Reset(rules, cleared, points);
	rules.coopDefense.serial = state.serial;
end

function CoopDefense.MoveTeamToOutpost(rules)
	local spawn = CoopDefense.Outpost();
	local home = spawn:GetWorldPos();
	local angles = spawn:GetAngles();
	for slot, player in ipairs(rules.game:GetPlayers() or {}) do
		if (rules:CoopIsAlive(player)) then
			local vehicleId = player.actor:GetLinkedVehicleId();
			local vehicle = vehicleId and System.GetEntity(vehicleId);
			if (vehicle and vehicle.vehicle) then vehicle.vehicle:ExitVehicle(player.id); end
			local pos = ground(home.x, home.y + (slot - 1) * 1.6, 0.4);
			rules.game:MovePlayer(player.id, pos, angles);
			player.actor:CoopEquipDefense(0, false);
		end
	end
end

function CoopDefense.Tick(rules)
	local state = rules.coopDefense;
	local players = {};
	for _, player in ipairs(rules.game:GetPlayers() or {}) do
		if (rules:CoopIsAlive(player)) then
			players[#players + 1] = { pos = player:GetWorldPos(), entity = player };
		end
	end
	if (#players == 0) then return; end
	if (not state.active) then
		local remaining = math.ceil(state.nextWaveAt - _time);
		if (remaining <= 0) then
			cleanup(state);
			beginWave(rules, state);
		elseif (remaining <= config.countdown and remaining ~= state.countdown) then
			state.countdown = remaining;
			announce(rules, "countdown", remaining);
		end
		return;
	end

	for _, unit in ipairs(state.vehicles) do updateVehicle(rules, state, unit, players); end
	if (state.spawnQueue) then return; end
	local alive = 0;
	local objectiveThreat = false;
	for _, id in ipairs(state.soldiers) do
		local soldier = System.GetEntity(id);
		if (soldier and not soldier:IsDead()) then
			alive = alive + 1;
			local vehicle = soldier.actor:GetLinkedVehicleId();
			if (not vehicle or not System.GetEntity(vehicle)) then
				advanceSoldier(soldier, players, state);
				local order = state.orders[id];
				if (state.objective and order and not order.path[order.leg]
					and distance3(soldier:GetWorldPos(), state.objective) < 4^2) then objectiveThreat = true; end
			end
		end
	end
	if (objectiveThreat) then
		if (not state.objectiveThreatAt) then
			state.objectiveThreatAt = _time;
			announce(rules, "breach", 0);
		elseif (_time - state.objectiveThreatAt >= 8) then
			CoopDefense.Retry(rules, true);
			announce(rules, "lost", 0);
			return;
		end
	else
		state.objectiveThreatAt = nil;
	end
	if (alive > 0) then return; end

	state.active = false;
	state.countdown = nil;
	state.nextWaveAt = state.test and math.huge or _time + config.intermission;
	local elapsed = _time - state.startedAt;
	local ratio = math.max(0, 1 - elapsed / math.max(1, config.fastClearSeconds));
	local bonus = math.floor(config.fastBonus * ratio + 0.5);
	state.budget = math.min(config.maxPoints, state.budget + config.pointsPerWave + bonus);
	rules.coopDefenseBudget = state.budget;
	rules.coopDefenseClearedWaves = state.wave;
	announce(rules, state.test and "test_complete" or "cleared", state.wave);
	System.LogAlways(string.format("[Defense] wave %d cleared in %.0f s, speed bonus %d, next budget %d",
		state.wave, elapsed, bonus, state.budget));
end
