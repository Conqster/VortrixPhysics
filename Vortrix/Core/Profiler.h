// Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#pragma once

#include "Core.h"


#if VX_PROFILING
#define VX_ENABLE_PROFILING
#endif // VX_PROFILING


#ifdef VX_ENABLE_PROFILING
#include <chrono>
#include "Logger.h"
#include "EProfileMode.h"
#include <unordered_map>

#include "Vortrix/Core/Atomics.h"

#if defined(TRACY_ENABLE)
#if VX_USE_TRACY
#include "External/TracyProfiler/tracy/Tracy.hpp"
#endif // VX_USE_TRACY

#endif // defined(TRACY_ENABLE)

#endif // VPHX_ENABLE_PROFILING
				

namespace vx
{
	namespace Profiler
	{
#ifdef VX_ENABLE_PROFILING

		struct alignas(32) ProfileData
		{
			static constexpr float kEwmaOldWeight = 0.9f;
			static constexpr float kEwmaNewWeight = 0.1f;

			ProfileData() = default;
			ProfileData(const ProfileData& other) {
				other.CopyState(*this);
			}

			/// Lifetime profile statistics
			uint64 samples = 0;
			double totalMs = 0.0;

			/// most recent sample
			float lastMs = 0.0f;

			/// smoothed real-time profiler v
			float avgMs = 0.0f;

			/// lifetime maxmimum
			float maxMs = 0.0f;

			std::atomic_flag sampleLock = ATOMIC_FLAG_INIT;

			double ArithmeticAvg() const { return (samples > 0) ? totalMs / double(samples) : 0.0; }
			void ResetAccumulation()
			{
				samples = 0;
				totalMs = 0.0;
			}

			void SafeResetAccumulation()
			{
				Lock();
				ResetAccumulation();
				UnLock();
			}

			VX_INLINE void CopyState(ProfileData& dest) const
			{
				dest.samples = samples;
				dest.totalMs = totalMs;
				dest.lastMs = lastMs;
				dest.avgMs = avgMs;
				dest.maxMs = maxMs;
			}

			void SafeCopy(ProfileData& dest)
			{
				Lock();
				CopyState(dest);
				UnLock();
			}

		private:
			VX_INLINE void Lock()
			{
				while (sampleLock.test_and_set(std::memory_order_acquire))
					_mm_pause(); ///relax cpu spin
			}

			VX_INLINE void UnLock()
			{
				sampleLock.clear(std::memory_order_release);
			}
		};

		class ProfilerCollector
		{
		public:
			static ProfilerCollector& Instance()
			{
				static ProfilerCollector inst;
				return inst;
			}

#define NEW_PROF

			ProfileData* TryGetProfileDataSlot(std::string_view name)
			{
				/// attempt to read 
				do
				{

					if (mSafeRead.load(std::memory_order_acquire))
					{
						auto it = mProfiles.find(name);
						if (it != mProfiles.end())
							return it->second.get();
						else
							return nullptr;
					}

					_mm_pause(); ///overspinnign cpu clock, slice time
				}
				///try again if we cant read
				while (true);

				VX_ASSERT(false);
			}

			/// returns true, if called successful create the slot
			/// false if not successfule or false due slot already created
			bool TryCreateProfileDataSlot(std::string_view name, float ms, ProfileData*& o_slot)
			{
				std::string key(name);
				bool observe_safe_read_write = true;
				for (;;)
				{

					if (mSafeRead.compare_exchange_weak(observe_safe_read_write, false, std::memory_order_acquire))
					{
						/// new profile data
						/// one thread, could particpate at a time
						/// 
						/// but a caveat, a thread could have beaten us to new allocation
						/// 
						//ProfileData& data = mProfiles[name]; //<- support caveat, since one thread a time, this gets/create based on condition

						auto it = mProfiles.find(key);
						if (it == mProfiles.end())
						{
							/// new data
							ProfileData data;
							data.totalMs = double(ms);
							data.lastMs = ms;
							data.avgMs = ms;
							data.samples = 1;
							data.maxMs = ms;

							/// could allocate & assign value 
							/// since this would be the only thread during allocation
							/// during 
							//Scope<ProfileData> slot_ptr = MakeScope<ProfileData>(data);
							//mProfiles[name] = std::move(slot_ptr);
							mProfiles[name] = MakeScope<ProfileData>(data);

							//o_slot = slot_ptr.get();
							o_slot = mProfiles[name].get();
							/// no we publish, so other threads can attempt read/write
							//re open atomic gate for all subsequent concureent readers
							mSafeRead.store(true, std::memory_order_release);
							return true; ///allocation and sample adding complete
						}

						/// another thread beat us, 
						/// break out for sample update
						o_slot = it->second.get();
						//target_profile_slot2 = it->second.get();
						//target_profile_slot.exchange(it->second, std::memory_order_relaxed);
						mSafeRead.store(true, std::memory_order_release);
						return false;
					}

					observe_safe_read_write = true;
					_mm_pause(); ///overspinnign cpu clock, slice time
				}

				VX_ASSERT(false);
			}
			



			void AddSampleSpin(std::string_view name, float ms)
			{
				/// read collector 
				/// 

				ProfileData* target_slot = TryGetProfileDataSlot(name);

				if (target_slot == nullptr)
				{
					if (TryCreateProfileDataSlot(name, ms, target_slot))
						return;
				}

				VX_ASSERT(target_slot);

				//target_slot->avgMs = target_slot->avgMs * ProfileData::kEwmaOldWeight + ms * ProfileData::kEwmaNewWeight;
				float weighted_ms = ms * ProfileData::kEwmaNewWeight;


				///few instructions, no allo, i/o, func calls 
				////spin to update, target
				while (target_slot->sampleLock.test_and_set(std::memory_order_acquire))
					_mm_pause(); ///relax cpu spin

				target_slot->lastMs = ms;
				target_slot->totalMs += double(ms);
				//target_slot->avgMs = target_slot->avgMs * ProfileData::kEwmaOldWeight + ms * ProfileData::kEwmaNewWeight;
				target_slot->avgMs = std::fma(target_slot->avgMs, ProfileData::kEwmaOldWeight, weighted_ms);
				target_slot->samples += 1;
				target_slot->maxMs = vx::Max(target_slot->maxMs, ms);


				target_slot->sampleLock.clear(std::memory_order_release);
			}

			void AddSample(std::string_view name, float ms)
			{
#ifdef NEW_PROF
				AddSampleSpin(name, ms);
#else
				std::string key(name);

				bool found = false;
				std::atomic<ProfileData>* target_profile_slot = nullptr;
				//std::atomic<vx::Scope<ProfileData>> target_profile_slot = { nullptr };

				//ProfileData* target_profile_slot2 = nullptr;


				/// attempt to read 
				do
				{

					if (mSafeRead.load(std::memory_order_acquire))
					{
						auto it = mProfiles.find(key);
						if (it != mProfiles.end())
						{
							target_profile_slot = it->second.get();
							//target_profile_slot2 = it->second.get();
							//target_profile_slot = it->second.get();
							//target_profile_slot.exchange(it->second, std::memory_order_relaxed);
							found = true;
						}
						else
							found = false;

						break;
					}

					_mm_pause(); ///overspinnign cpu clock, slice time
				}
				///try again if we cant read
				while (true);


				if (!found)
				{
					/// extra caveat, more than one thread might fail to find a slot 
					/// so one should attempt allocation while other loops, for turn
					/// 
					
					bool safe_read_write = true;
					for (;;)
					{

						if (mSafeRead.compare_exchange_weak(safe_read_write, false, std::memory_order_acquire))
						{
							/// new profile data
							/// one thread, could particpate at a time
							/// 
							/// but a caveat, a thread could have beaten us to new allocation
							/// 
							//ProfileData& data = mProfiles[name]; //<- support caveat, since one thread a time, this gets/create based on condition

							auto it = mProfiles.find(key);
							if (it == mProfiles.end())
							{
								/// new data
								ProfileData data;
								data.totalMs = double(ms);
								data.lastMs = ms;
								data.avgMs = ms;
								data.samples = 1;
								data.maxMs = ms;

								/// could allocate & assign value 
								/// since this would be the only thread during allocation
								/// during 
								mProfiles[name] = vx::MakeScope<std::atomic<ProfileData>>(data);
								//mProfiles[name] = vx::MakeScope<ProfileData>(data);

								/// no we publish, so other threads can attempt read/write
								//re open atomic gate for all subsequent concureent readers
								mSafeRead.store(true, std::memory_order_release);
								return; ///allocation and sample adding complete
							}
							
							/// another thread beat us, 
							/// break out for sample update
							target_profile_slot = it->second.get();
							//target_profile_slot2 = it->second.get();
							//target_profile_slot.exchange(it->second, std::memory_order_relaxed);
							mSafeRead.store(true, std::memory_order_release);
							break;
						}
						safe_read_write = true;
						_mm_pause(); ///overspinnign cpu clock, slice time
					}
				}


				VX_ASSERT(target_profile_slot);
				ProfileData old_profile_data = target_profile_slot->load(std::memory_order_acquire);

				//vx::Scope<ProfileData> old_profile_data = target_profile_slot.load(std::memory_order_acquire);
				//VX_ASSERT(old_profile_data);
				for (;;)
				{
					ProfileData data;
					data.lastMs = ms;
					data.totalMs = old_profile_data.totalMs + double(ms);
					data.avgMs = old_profile_data.avgMs * ProfileData::kEwmaOldWeight + ms * ProfileData::kEwmaNewWeight;
					data.samples = old_profile_data.samples + 1;
					data.maxMs = vx::Max(old_profile_data.maxMs, ms);


					//int old_target_sample_count;
					////have a struct 
					//struct {
					//	/// this struct as a key 
					//	/// so an update points to a specific address
					//	/// sample count define, update slot 
					//	/// 
					//	/// if 2 thread are in race, 
					//	/// both observes 100 sample count, at initial capture state 
					//	/// when a thread beats the other to update 
					//	/// 
					//	/// struct [dataPtr, samplecountidx] other would observe [vaild, invalid] 
					//	/// then fails sparesly, and trises again
					//	/// 
					//	/// a struct would require an import of atomics for linux clang
					//	/// so a work around is bit packing
					//	/// on 64 bits pointer is 8bytes, and sample is 8bytes
					//	/// 
					//	/// [8bytes][8bytes]
					//	/// [16bytes] => 
					//	ProfileData* dataPtr;
					//	int sampleCount;
					//};
					//struct cheeky {
					//	__int128_t
					//};
					//std::atomic<int> target_sample_count;
					//if (target_sample_count.compare_exchange_weak(old_target_sample_count, old_target_sample_count + 1, std::memory_order_release))
					//{
					//	return;
					//}
					////update values 
					//std::atomic<vx::Scope<ProfileData>> target_profile_slot = { nullptr };
					//target_profile_slot->compare_ex

					if(target_profile_slot->compare_exchange_weak(old_profile_data, data, std::memory_order_release))
						return;


					/////compute data 
					/////
					///// data.totalMS
					///// etc
					//std::atomic<uint64> sample_sync_count;
					//if (sample_sync_count.compare_exchange_weak(old_profile_data.samples,
					//	old_profile_data.samples + 1, std::memory_order_relaxed))
					//{
					//	///update slot#
					//	//profile data
					//	// assign values
					//}

					/// failed 
					_mm_pause(); ///overspinnign cpu clock, slice time
					old_profile_data = target_profile_slot->load(std::memory_order_acquire);
				}
#endif // NEW_PROF
			}

#ifdef NEW_PROF
			const std::unordered_map<std::string_view, vx::Scope<ProfileData>>& UnsafeProfiles() const { return mProfiles; }
#else
			const std::unordered_map<std::string_view, vx::Scope<std::atomic<ProfileData>>>& UnsafeProfiles() const { return mProfiles; }
			//const std::unordered_map<std::string_view, std::atomic<vx::Scope<ProfileData>>>& UnsafeProfiles() const { return mProfiles; }
#endif // NEW_PROF

			void ResetProfiles()
			{
				mProfiles.clear();
			}
			std::unordered_map<std::string_view, ProfileData> CopyProfiles()
			{
				bool safe_read = true;
				std::unordered_map<std::string_view, ProfileData> snapshots;
				snapshots.reserve(mProfiles.size());
				for (;;)
				{
					if (mSafeRead.compare_exchange_weak(safe_read, false, std::memory_order_acquire))
					{

						for (const auto& [name, atomic_profile_ptr] : mProfiles)
						{
							if (atomic_profile_ptr)
							{
#ifdef NEW_PROF
								atomic_profile_ptr->CopyState(snapshots[name]);
#else
								snapshots[name] = atomic_profile_ptr->load(std::memory_order_relaxed);
#endif // NEW

							}
						}


						//re open atomic gate for all subsequent concureent readers
						mSafeRead.store(true, std::memory_order_release);
						return snapshots;
					}

					safe_read = true;
					_mm_pause(); ///cpu yield
				}
			}

			struct ExportSnapshot
			{
				ProfileData metrics;
				std::string_view name;
			};
			
			std::vector<ExportSnapshot> SnapshotProfiles()
			{
				bool safe_read = true;
				std::vector<ExportSnapshot> snapshots;
				snapshots.reserve(mProfiles.size());
				for (;;)
				{
					if (mSafeRead.compare_exchange_weak(safe_read, false, std::memory_order_acquire))
					{

						for (const auto& [name, atomic_profile_ptr] : mProfiles)
						{
							if (atomic_profile_ptr)
							{
#ifdef NEW_PROF
								ExportSnapshot export_snap;
								atomic_profile_ptr->CopyState(export_snap.metrics);
								export_snap.name = name;
								snapshots.emplace_back(export_snap);
								//auto t = snapshots.emplace_back({ {}, name});
#else
								snapshots.push_back({ atomic_profile_ptr->load(std::memory_order_relaxed), name });
#endif // NEW_PROF

							}
						}


						//re open atomic gate for all subsequent concureent readers
						mSafeRead.store(true, std::memory_order_release);
						return snapshots;
					}

					safe_read = true;
					_mm_pause(); ///cpu yield
				}
			}

		private:
			std::atomic<bool> mSafeRead = true;
#ifdef NEW_PROF
		std::unordered_map<std::string_view, vx::Scope<ProfileData>> mProfiles;
#else
		std::unordered_map<std::string_view, vx::Scope<std::atomic<ProfileData>>> mProfiles;
#endif // #define NEW_PROF

			//std::unordered_map<std::string_view, vx::Scope<ProfileData>> mProfiles;
			//std::unordered_map<std::string_view, std::atomic<vx::Scope<ProfileData>>> mProfiles;
		};



		class TimeTaken
		{
		public:
			explicit TimeTaken(const char* name,
				float* duration,
				bool log,
				ProfileMode mode = ProfileMode::Deterministic) :
				//mStart({}),
				mStart(std::chrono::time_point<Clock>{}),
				mName(name),
				mDurationMS(duration),
				bLog(log),
				mSampleRate(sDefaultGlobalSampleRate),
				bActive(false),
				mMode(mode)
			{
				Query();
			}

			//TimeTaken(const char* name,
			//	float* duration,
			//	bool log,
			//	ProfileMode mode = ProfileMode::Deterministic) :
			//	mStart({}),
			//	mName(name),
			//	mDurationMS(duration),
			//	bLog(log),
			//	mSampleRate(sDefaultGlobalSampleRate),
			//	bActive(false),
			//	mMode(mode)
			//{
			//	Query();
			//}
			explicit TimeTaken(const char* name,
				float* duration, ProfileMode mode = ProfileMode::Deterministic) :
				mStart(std::chrono::time_point<Clock>{}),
				mName(name),
				mDurationMS(duration),
				bLog(true),
				mSampleRate(sDefaultGlobalSampleRate),
				bActive(false),
				mMode(mode)
			{
				Query();
			}

			explicit TimeTaken(const char* name,
				uint32_t sample_rate, ProfileMode mode = ProfileMode::Deterministic) :
				mStart(std::chrono::time_point<Clock>{}),
				mName(name),
				mDurationMS(nullptr),
				bLog(true),
				mSampleRate(sample_rate),
				bActive(false),
				mMode(mode)
			{
				Query();
			}


			explicit TimeTaken(const char* name, ProfileMode mode = ProfileMode::Deterministic) :
				mStart(std::chrono::time_point<Clock>{}),
				mName(name),
				mDurationMS(nullptr),
				bLog(true),
				mSampleRate(sDefaultGlobalSampleRate),
				bActive(false),
				mMode(mode)
			{
				Query();
			}

			//void Query(const char* name, float* duration, bool b_log, 
			//	ProfileMode mode, uint32_t sample_rate) 
			void Query()
			{
				//Only profile if mode matches filter
				if (!Contains(sActiveFilters, mMode))
				{
					bActive = false;
					return;
				}

				switch (mMode)
				{
				case ProfileMode::Deterministic:
					//increment the counter for this scope
					bActive = (++sScopeCounter[mName] % mSampleRate == 0);
					break;

				case ProfileMode::VariableRate:
				{
					auto now = Clock::now();
					float elapsed = std::chrono::duration<float>(now - sLastSampleTime[mName]).count();
					if (elapsed > sSampleIntervalSeconds)
					{
						sLastSampleTime[mName] = now;
						bActive = true;
					}
				}
					break;
				case ProfileMode::None:
				case ProfileMode::All:
					break;
				}

				if (bActive)
					mStart = Clock::now();

			}

			~TimeTaken()
			{
				if (!bActive)
					return;

				auto end = Clock::now();
				float ms = std::chrono::duration<float, std::milli>(end - mStart).count();

				if (mDurationMS)
					*mDurationMS = ms;
				if (sAllowConsoleLog && bLog)
					VX_LOG_INFO(mName, " - time: ", ms, "ms.");

				ProfilerCollector::Instance().AddSample(mName, ms);
			}

			//set global rate
			static void SetDefaultGlobalSampleRate(const uint32_t value) { sDefaultGlobalSampleRate = Max(value, uint(1)); }
			static void SetSampleIntervalSeconds(const float value) { sSampleIntervalSeconds = value; }
			static void SetProfileFilter(ProfileMode filter) { sActiveFilters = filter; }
			static void SetAllowConsoleLog(bool value) { sAllowConsoleLog = value; }

		private:
			using Clock = std::chrono::steady_clock;
			//using ClockDuration = std::chrono::duration;
			std::chrono::time_point<Clock> mStart;
			const char* mName;
			float* mDurationMS = nullptr;
			bool bLog = true;
			uint32_t mSampleRate = 1;
			bool bActive = false;
			ProfileMode mMode = ProfileMode::Deterministic;


			//static counter Per scope counter
			inline static std::unordered_map<std::string_view, uint32_t> sScopeCounter;
			inline static std::unordered_map<std::string_view, Clock::time_point> sLastSampleTime;
			inline static uint32_t sDefaultGlobalSampleRate = 30; //every 30 physics step
			inline static float sSampleIntervalSeconds = 0.5f;
			inline static ProfileMode sActiveFilters = ProfileMode::All;
			inline static bool sAllowConsoleLog = true;
		}; //TimeTaken struct

	} //Profiler namespace
} //vx namespace
	


	#define VX_PROFILER_FUNCTION_NO_PARAM(name, mode) \
		vx::Profiler::TimeTaken VX_CONCAT(scope_time_, __LINE__)(name, mode)
	
	#define VX_PROFILER_FUNCTION_WITH_PARAM(name, mode, ...) \
		vx::Profiler::TimeTaken VX_CONCAT(scope_time_, __LINE__)(name, ##__VA_ARGS__, mode)
	
	
	#if VX_USE_TRACY
	
		#define VX_MARK_NEW_FRAME FrameMark
		
		#define VX_PROFILE_SCOPE(name, ...) ZoneScopedN(name)
		
		#define VX_PROFILE_FUNCTION(...) ZoneScoped
		
		#define VX_VARIABLE_PROFILE_SCOPE(name, ...) ZoneScopedN(name)
		
		#define VX_VARIABLE_PROFILE_FUNCTION(...) ZoneScoped
	
	#else
	
		#define VX_MARK_NEW_FRAME
		
		#define VX_PROFILE_SCOPE(name, ...) \
			VX_SELECT_2(name, VX_PROFILER_FUNCTION_NO_PARAM, VX_PROFILER_FUNCTION_WITH_PARAM) \
			(name, vx::Profiler::ProfileMode::Deterministic, ##__VA_ARGS__) 

		//#define VX_PROFILE_FUNCTION(...) \
		//	Profiler::TimeTaken VX_CONCAT(scope_time_, __LINE__)(__func__, __VA_ARGS__, Profiler::ProfileMode::Deterministic)
		
		//#define VX_PROFILE_FUNCTION(...) ((void)0)
		#define VX_PROFILE_FUNCTION(...) \
			EXPAND_MACRO(VX_SELECT_2(__func__, VX_PROFILER_FUNCTION_NO_PARAM, VX_PROFILER_FUNCTION_WITH_PARAM) \
			(__func__, vx::Profiler::ProfileMode::Deterministic, ##__VA_ARGS__) )
		
		
		
		#define VX_VARIABLE_PROFILE_SCOPE(name, ...) \
			VX_SELECT_2(name, VX_PROFILER_FUNCTION_NO_PARAM, VX_PROFILER_FUNCTION_WITH_PARAM) \
				(name, vx::Profiler::ProfileMode::VariableRate, ##__VA_ARGS__)
		
		#define VX_VARIABLE_PROFILE_FUNCTION(...) \
			EXPAND_MACRO(VX_SELECT_2(__func__, VX_PROFILER_FUNCTION_NO_PARAM, VX_PROFILER_FUNCTION_WITH_PARAM) \
				(__func__, vx::Profiler::ProfileMode::VariableRate, ##__VA_ARGS__) )
	
	#endif // VX_USE_TRACY
	
	#define SET_VX_PROFILER_GLOBAL_SAMPLE_RATE(rate) vx::Profiler::TimeTaken::SetDefaultGlobalSampleRate(rate)
	#define SET_VX_PROFILER_SAMPLE_INTERVAL_SECONDS(rate) vx::Profiler::TimeTaken::SetSampleIntervalSeconds(rate)
	#define SET_VX_PROFILER_FILTER(filter) Profiler::TimeTaken::SetProfileFilter(filter)
	#define SET_VX_PROFILER_ALLOW_CONSOLE_LOG(value) Profiler::TimeTaken::SetAllowConsoleLog(value)
	
	#define VX_PROFILER_DETERMINISTIC vx::Profiler::ProfileMode::Deterministic
	#define VX_PROFILER_VARIABLERATE vx::Profiler::ProfileMode::VariableRate
		
#else

	#define VX_MARK_NEW_FRAME

	#define VX_PROFILE_SCOPE(...) ((void)0)
	#define VX_PROFILE_FUNCTION(...) ((void)0)

	#define VX_VARIABLE_PROFILE_FUNCTION(...) ((void)0)
	#define VX_VARIABLE_PROFILE_SCOPE(...) 

	#define PROFILE_FUNCTION_SAMPLE(...) ((void)0)
	#define SET_VX_PROFILER_GLOBAL_SAMPLE_RATE(rate) ((void)0)
	#define SET_VX_PROFILER_SAMPLE_INTERVAL_SECONDS(rate) ((void)0)
	#define SET_VX_PROFILER_FILTER(filter) ((void)0)
	#define SET_VX_PROFILER_ALLOW_CONSOLE_LOG(value) ((void)0)
	
	#define VX_PROFILER_DETERMINISTIC 0
	#define VX_PROFILER_VARIABLERATE 0
#endif // VX_ENABLE_PROFILING