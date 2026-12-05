-- Server settings shared by both Defense maps. Restart the map after editing.
CoopDefenseConfig = {
	startPoints = 18,
	pointsPerWave = 4,
	fastBonus = 3,
	fastClearSeconds = 90,
	maxPoints = 62,
	maxEnemies = 34, -- Includes vehicle crews.
	firstVehicleWave = 3,
	minInfantry = 8,
	preparation = 12,
	intermission = 30,
	countdown = 5,
	spawnInterval = 0.20,
	transportSupport = 12,
	transportTimeout = 180,
	cost = { rifle = 2, sniper = 4, law = 4, gauss = 6, suit = 7, jeep = 8, truck = 8, tank = 16, heli = 20 },
	unlockAt = { sniper = 17, law = 20, gauss = 27, suit = 31, jeep = 16, truck = 22, tank = 32, heli = 40 },
	vehicleOrder = { "jeep", "truck", "tank", "heli" },
	specialistOrder = { "suit", "gauss", "law", "sniper" },
	layouts = {
		school = {
			-- Original village jeep, approach road, second tank and helicopter positions.
			jeep = { {1331.98, 1628.30}, {1322, 1627} },
			truck = { {1236.34, 1660.76}, {1235, 1645} },
			tank = { {1313.92, 1690.96}, {1325, 1640} },
			heli = { {1260.17, 1711.36} },
		},
		tank = {
			jeep = { {1190, 2441}, {1008, 2343}, {934, 2435} },
			truck = { {1214, 2330}, {1024, 2344}, {918, 2480} },
			tank = { {1259, 2333}, {1013, 2342}, {940, 2411} },
			heli = { {1240, 2700} },
		},
	},
};
