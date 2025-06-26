#include "Engine.h"
#pragma once
#include <iostream>
#include <chrono>
#include <string>
#include <thread>
#include <fstream>
#include "SparseSetECS/World.h"
#include "ArchetypeECS/World.h"

bool Weave::Engine::HandleWindowClosed()
{
	windowClosed = true;
	return true;
}

bool Weave::Engine::HandleWindowMinimised(bool minimised)
{
	windowMinimised = minimised;
	return true;
}

bool Weave::Engine::HandleWindowResized(Mathematics::Vector2<int> newWindowSize)
{
	renderer->HandleSurfaceResized(newWindowSize);
	return true;
}

Weave::Engine::Engine(Renderer* renderer, Window* window)
{
	this->renderer = renderer;
	this->window = window;

	windowClosed = false;
	windowMinimised = false;
}

Weave::Engine::~Engine() { }

void Weave::Engine::Init()
{
	Mathematics::Vector2<uint16_t> gridSize { 250, 250 };

	window->Init({1000, 1000});
	renderer->Init(*window, gridSize);

	window->OnWindowClosed.Subscribe(std::ref(*this), &Engine::HandleWindowClosed);
	window->OnWindowMinimised.Subscribe(std::ref(*this), &Engine::HandleWindowMinimised);
	window->OnWindowResized.Subscribe(std::ref(*this), &Engine::HandleWindowResized);

	uint16_t frameCount = 0;

	ECS::SparseSetWorld world;

	for (uint16_t i = 0; i < (gridSize.x * gridSize.y); i++)
	{
		int row = i / gridSize.x;
		int col = i % gridSize.x;

		constexpr int offsets[8][2] = {
			{-1, -1}, {-1, 0}, {-1, 1},
			{ 0, -1},          { 0, 1},
			{ 1, -1}, { 1, 0}, { 1, 1}
		};

		uint16_t neighbours[8];

		for (int k = 0; k < 8; ++k) {
			int nr = row + offsets[k][0];
			int nc = col + offsets[k][1];

			// Bounds check
			if (nr >= 0 && nr < gridSize.y && nc >= 0 && nc < gridSize.x) 
				neighbours[k] = nr * gridSize.x + nc;
			else
				neighbours[k] = UINT16_MAX;
		}

		bool isLive = (0 + (rand() % (1 - 0 + 1)) == 1);

		ECS::EntityID newEntity = world.CreateEntity();
		world.AddComponent<CellData>(newEntity, { isLive, i, neighbours[0], neighbours[1], neighbours[2], neighbours[3], neighbours[4], neighbours[5], neighbours[6], neighbours[7]});
	}

	std::vector<uint32_t> currentBitset;
	currentBitset.resize(((gridSize.x * gridSize.y) + 31) / 32);
	std::vector<uint32_t> lastBitset;
	lastBitset.resize(((gridSize.x * gridSize.y) + 31) / 32);

	ECS::Query<CellData> cells = world.CreateQuery<CellData>();

	for (auto [entity, data] : cells)
	{
		if (!data.isLive)
			continue;

		size_t byteIndex = data.ID / 32;
		size_t bitPosition = data.ID % 32;

		lastBitset[byteIndex] |= (1 << bitPosition);
	}

	std::chrono::steady_clock::time_point startTime = std::chrono::steady_clock::now();

	while (!windowClosed)
	{
		window->Update();

		if (windowMinimised)
			continue;

		currentBitset.assign(currentBitset.size(), 0);

		for (auto [entity, data] : cells)
		{
			if (data.isLive)
			{
				size_t byteIndex = data.ID / 32;
				size_t bitPosition = data.ID % 32;

				currentBitset[byteIndex] |= (1 << bitPosition);
			}

			uint8_t livingNeighbours = 0;

			for (uint16_t neighbour : data.neighbourIDs)
			{
				if (neighbour == UINT16_MAX)
					continue;

				size_t neighbourByteIndex = neighbour / 32;
				size_t neighbourBitPosition = neighbour % 32;

				if (lastBitset[neighbourByteIndex] & (1 << neighbourBitPosition))
				{
					livingNeighbours++;
				}
			}

			if (data.isLive && livingNeighbours < 2)
			{
				data.isLive = false;
				continue;
			}

			if (!data.isLive && livingNeighbours == 3)
			{
				data.isLive = true;
				continue;
			}

			if (data.isLive && livingNeighbours < 4)
			{
				continue;
			}

			data.isLive = false;
		}

		renderer->Draw(currentBitset);
		lastBitset = currentBitset;

		frameCount++;

		std::chrono::steady_clock::time_point currentTime = std::chrono::steady_clock::now();
		std::chrono::seconds elapsedTime = std::chrono::duration_cast<std::chrono::seconds>(currentTime - startTime);

		if (elapsedTime.count() >= 1)
		{
			window->SetTitle((std::to_string(frameCount) + " fps").c_str());

			frameCount = 0;
			startTime = std::chrono::steady_clock::now();
		}
	}

	delete renderer;
	window->Cleanup();
	delete window;
}