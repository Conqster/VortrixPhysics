// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2026 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include <vector>
#include <string>


struct ResourceDebug
{
	std::string name = "Unknown";
};


class Texture;

template<typename AssetType>
class ResourceRegistry
{
	using Idx = unsigned int;
	static constexpr Idx kInvalidIdx = 0xffffffff;
public: 
	static ResourceRegistry& Instance()
	{
		static ResourceRegistry inst;
		return inst;
	}

	Idx Register(AssetType* asset)
	{
		mAssets.push_back(asset);
		mAssetsName.push_back({});
		return static_cast<Idx>(mAssets.size() - 1);
	}

	void Unregister(AssetType* assets);

	void SetAssetName(Idx idx, const std::string& name) { mAssetsName[idx].name = name; }
	std::string_view GetAssetName(Idx idx) { return mAssetsName[idx].name; }

	const std::vector<AssetType*>& GetAll() const
	{
		return mAssets;
	}
private:
	friend Texture;

	std::vector<AssetType*> mAssets;
	std::vector<ResourceDebug> mAssetsName;
};


using TextureRegistry = ResourceRegistry<Texture>;
extern template class ResourceRegistry<Texture>;
