#include "stdafx.h"
#include "actor/EnemySpawner.h"

#include "actor/BattleCharacter.h"
#include "param/GameParam.h"

void EnemySpawner::Init(const BattleCharacter* player)
{
	m_player = player;
	m_nextSpawnIndex = 0;

	const std::vector<SpawnParam::Point>& points = nsGameParam::Get().spawn.points;
	m_spawns.resize(points.size());

	for (size_t i = 0; i < points.size(); i++)
	{
		const SpawnParam::Point& point = points[i];
		Spawn& spawn = m_spawns[i];
		spawn.param = nsGameParam::FindEnemy(point.chara);
		spawn.position = Vector3(point.position[0], point.position[1], point.position[2]);
		spawn.respawnTime = point.respawnTime;
		spawn.respawnRadius = point.respawnRadius;
		if (point.hasPatrol)
		{
			spawn.controller.SetPatrol(spawn.position, Vector3(point.patrolTo[0], point.patrolTo[1], point.patrolTo[2]));
		}
	}
}

void EnemySpawner::Update()
{
	const float dt = g_gameTime->GetFrameDeltaTime();

	for (Spawn& spawn : m_spawns)
	{
		BattleCharacter* enemy = spawn.enemy.Get();

		if (spawn.respawnTime <= 0.0f || enemy == nullptr || enemy->IsActive())
		{
			continue;
		}

		// 区間の外では進めない（遠くで勝手に湧き直さないように）
		const Vector3 toPlayer = m_player->GetPosition() - spawn.position;
		if (toPlayer.LengthSq() > spawn.respawnRadius * spawn.respawnRadius)
		{
			continue;
		}

		spawn.respawnTimer -= dt;
		if (spawn.respawnTimer <= 0.0f)
		{
			enemy->Respawn(spawn.position);
			spawn.respawnTimer = spawn.respawnTime;
			spawn.controller.Reset();
		}
	}
}

void EnemySpawner::DeleteAll()
{
	for (Spawn& spawn : m_spawns)
	{
		BattleCharacter* enemy = spawn.enemy.Get();
		if (enemy != nullptr)
		{
			DeleteGO(enemy);
		}
	}
}

void EnemySpawner::Reset()
{
	for (Spawn& spawn : m_spawns)
	{
		BattleCharacter* enemy = spawn.enemy.Get();
		if (enemy == nullptr)
		{
			SpawnEnemy(spawn);
			spawn.controller.Reset();
			continue;
		}

		enemy->Respawn(spawn.position);
		spawn.controller.Reset();
		spawn.respawnTimer = spawn.respawnTime;
	}
}

void EnemySpawner::SpawnEnemy(Spawn& spawn)
{
	BattleCharacter* enemy = NewGO<BattleCharacter>(0, "enemy");
	enemy->SetStartPosition(spawn.position);
	spawn.controller.SetOwner(enemy);
	spawn.controller.SetTarget(m_player);

	if (spawn.param->hasShooter)
	{
		spawn.controller.InitShooter(spawn.param->shooter);
	}

	enemy->SetController(&spawn.controller);
	enemy->SetParam(*spawn.param);
	enemy->SetReuseOnDefeat(spawn.respawnTime > 0.0f);

	spawn.enemy.Reset(enemy);
	spawn.respawnTimer = spawn.respawnTime;
}

bool EnemySpawner::SpawnNext()
{
	int spawnNum = 0;

	// 前に出した敵の準備（Start は何フレームかに分かれている）が終わるまで、次を出さない
	// 2 体の Start が同じフレームに重なって、1 フレームが重くならないように
	if (m_nextSpawnIndex > 0)
	{
		const BattleCharacter* last = m_spawns[m_nextSpawnIndex - 1].enemy.Get();
		if (last != nullptr && !last->IsStart())
		{
			return false;
		}
	}

	while (m_nextSpawnIndex < static_cast<int>(m_spawns.size()) && spawnNum < SPAWN_NUM_PER_CALL)
	{
		SpawnEnemy(m_spawns[m_nextSpawnIndex]);
		m_nextSpawnIndex++;
		spawnNum++;
	}
	return m_nextSpawnIndex >= static_cast<int>(m_spawns.size());
}

bool EnemySpawner::IsAllStarted() const
{
	for (const Spawn& spawn : m_spawns)
	{
		const BattleCharacter* enemy = spawn.enemy.Get();
		// まだ出していない（nullptr）か、Start が終わっていなければ false
		if (enemy == nullptr || !enemy->IsStart())
		{
			return false;
		}
	}
	return true;
}
