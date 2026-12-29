// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#include "Vortrix/Core/HeapMemoryProfile.h"

#include "Application.h"
#include "SampleFramework/Input/InputSystem.h"

#include "SampleFramework/VxGLPlatform.h"


#include "SampleFramework/Utils/Util.h"

#include "Vortrix/Particles/ParticleWorld.h"
#include "Vortrix/Particles/Particle.h"
#include "Vortrix/PhysicsWorld.h"

#include "Vortrix/Core/Profiler.h"
#include "SampleFramework/Renderer/DebugGizmosRenderer.h"
//#include <Vortrix/Visuals/Renderers.h>
//#include "Vortrix/ForceSolver/Particle2PointOscillatingSpringSolver.h"

#include "Vortrix/Geometry/OBB.h"

#if defined(_MSC_VER) && defined(__clang__)
VX_CLANG_SUPPRESS_WARNING_PUSH("-Wnontrivial-memcall")
#endif //defined(_MSC_VER) && defined(__clang__)

#include <External/imgui/imgui.h>
#include <External/imgui/imgui_impl_glfw.h>
#include <External/imgui/imgui_impl_opengl3.h>

#if defined(_MSC_VER) && defined(__clang__)
VX_CLANG_SUPPRESS_WARNING_POP
#endif //defined(_MSC_VER) && defined(__clang__)

#include "Vortrix/Dynamics/Body/Body.h"

#include "Vortrix/Collision/Shapes/Shape.h"
#include "Vortrix/Collision/Shapes/SphereShape.h"
#include "Vortrix/Collision/Shapes/BoxShape.h"
#include "Vortrix/Collision/Shapes/CapsuleShape.h"

#include "Vortrix/Collision/Broadphase/BroadphasePair.h"
#include "Vortrix/Collision/Broadphase/BVHBroadphase.h"
#include <algorithm>


#include "Vortrix/Maths/ViewProjection.h"

#include "Vortrix/Collision/Narrowphase/NarrowphaseQueryStat.h"
#include "Vortrix/Visuals/RenderSettings.h"


#include "SampleFramework/Scenarios/SimpleBasicScenario.h"
#include "SampleFramework/Scenarios/RestitutionScenario.h"
#include "SampleFramework/Scenarios/FrictionScenario.h"
#include "SampleFramework/Scenarios/BoxStackScenario.h"
#include "SampleFramework/Scenarios/BoxPyramidStackScenario.h"
#include "SampleFramework/Scenarios/JengaScenario.h"
#include "SampleFramework/Scenarios/WorldQueriesScenario.h"
#include "SampleFramework/Scenarios/JointScenario.h"
#include "SampleFramework/Scenarios/PointConstraintScenario.h"
#include "SampleFramework/Scenarios/RagdollScenario.h"
#include "SampleFramework/Scenarios/EmptyScenario.h"
#include "SampleFramework/Scenarios/RandomSpreadBodiesScenario.h"
#include "SampleFramework/Scenarios/LoadedFromDiskScenario.h"
#include "SampleFramework/Scenarios/PendulumScenario.h"
//#include "SampleFramework/Scenarios/MegaIslandScenario.h"


#include "SampleFramework/Instrumentation/ExportProfilingData.h"


#include "Vortrix/Core/ScratchAllocator.h"

#include "Vortrix/Dynamics/IslandCoordinator.h"


#include "SampleFramework/ScenarioSerialiser.h"

#include "Vortrix/Dynamics/RagdollBuilder.h"

#include "Vortrix/Core/TaskCoordinator.h"


Application* CreateApplication(const ApplicationSpecification& app_spec)
{
	return new Application(app_spec);
}

using namespace InputSystem;
using namespace vx;




void Application::LoadScenarioWindow()
{
	if (ImGui::Begin("Load Scenario From Disk", &mPhysicsUIPanels.loadScenarioWindow))
	{
		const char* dir = serialiser::defaulfDirectory;
		ImGui::Text("%s", dir);
		
		std::filesystem::path dir_path = dir;


		vx::StackString<32> hover("");
		static vx::StackString<32> selected("");
		if (ImGui::BeginTable("table0", 1, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			try
			{
				for (auto& entry : std::filesystem::directory_iterator(dir_path))
				{
					if (!entry.is_regular_file() && entry.path().extension() != ".json")
						continue;

					ImGui::PushID(entry.path().c_str());

					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);

					vx::StackString<32> name;
					name << entry.path().filename().string().c_str();

					if (ImGui::Selectable(name.Data(), selected.Data() == name.Data(), ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick))
					{
						selected.Clear();
						selected << entry.path().filename().string().c_str();
					}

					if (ImGui::IsItemHovered())
					{
						hover.Clear();
						hover << entry.path().filename().string().c_str();
					}
					ImGui::PopID();
				}
			}
			catch(std::exception& e)
			{
				EditorUI::TextColoured(vx::Colour::sRed, e.what());
				VX_LOG_WARN(e.what());
			}

			ImGui::EndTable();
		}
		
		ImGui::Text("Hovered: %s", hover.Data());
		ImGui::Text("Selected: %s", selected.Data());

		if (!selected.Empty())
		{
			std::filesystem::path _file_path = dir_path;
			_file_path += selected.Data();
			if (std::filesystem::is_regular_file(_file_path) && _file_path.extension() == ".json")
			{
				(mCurrScenario) ? mCurrScenario->OnClose() : void(0);

				if (mLoadedFromDiskScenario == nullptr)
					mLoadedFromDiskScenario = new LoadedFromDiskScenario;

				///set path
				mLoadedFromDiskScenario->mFilePath.Clear();
				mLoadedFromDiskScenario->mFilePath << dir_path.string().c_str() << selected;

				mCurrScenario = mLoadedFromDiskScenario;
				mPhysicsDebugState.triggerReset = true;
				mPhysicsAppSetting.StateStats().paused = true;


				///handled 
				selected.Clear();
			}
		}

	}
	ImGui::End();
}

void Application::ScenariosInspectionPanel_Details()
{

	if (mCurrScenario)
	{
		EditorUI::TextColoured(EditorUI::kAccent, "Scene: %s", mCurrScenario->Name());
		ImGui::Text("Info: %s", mCurrScenario->Info());

		bool base_scenario_mouse_cast = mCurrScenario->GetAllowBaseScenarioMouseCast();
		if (ImGui::Checkbox("Allow base scenario mouse cast", &base_scenario_mouse_cast))
			mCurrScenario->SetAllowBaseScenarioMouseCast(base_scenario_mouse_cast);
		ImGui::Checkbox("Use physics constraint for interaction", &mCurrScenario->UsePhysicsConstraintForInteraction());
	}
	else
		ImGui::TextColored(ImVec4(1, 0, 0, 1), "No Active Scenario");

	if (ImGui::Button("Load from disk"))
		mPhysicsUIPanels.loadScenarioWindow = true;

	ImGui::SeparatorText("Run All Scenarios");

	EditorUI::SliderFloat("Run scenario duration", &mRunningScenarioDuration, 0.1f, 10.0f);
	ImGui::Text("Current: %f", mCurrentScenarioDuration);
	static int triggered_count = 0;
	int ran = vx::Max(int(triggered_count-mPendingRunScenarios.size()), 0);
	ImGui::Text("Running: %d of %d", ran, triggered_count);
	ImGui::Text("Pending Count: %d", int(mPendingRunScenarios.size()));
	//bool run_all = false;
	if (ImGui::Button("Run All"))
	{
		//loop through scenarios
		std::vector<ScenarioCatergory*> _catergories;
		_catergories.push_back(&mScenarioCatergoies);
		while (!_catergories.empty())
		{
			ScenarioCatergory* c = _catergories.front();
			for (auto& _c : c->catergories)
				_catergories.push_back(&_c);

			for (auto& s : c->scenarios)
				mPendingRunScenarios.push_back(s.get());

			//swap to back then pop
			std::swap(_catergories.front(), _catergories.back());
			_catergories.pop_back();
		}

		mCurrentScenarioDuration = mRunningScenarioDuration + 0.1f;
		triggered_count = (int)mPendingRunScenarios.size();
		mPhysicsAppSetting.Pause(false);
	}

	if (ImGui::TreeNodeEx("Save Scenario", EditorUI::kTreeNodeFlags))
	{
		int _max_bodies, _max_body_pairs, _max_constact_constraints;
		PhysicsWorld::GenerateWorldDefaultConfig(_max_bodies, _max_body_pairs, _max_constact_constraints);

		int avg_max_body_pair = 8, avg_contact_per_body = 4;
		static bool use_def_phy_config = true;
		ImGui::Checkbox("Use Default Physics Config", &use_def_phy_config);
		ImGui::DragInt("Max Bodies", &_max_bodies);
		ImGui::DragInt("Avr Max Body Pair", &avg_max_body_pair);
		ImGui::DragInt("Avr Contact Per Body", &avg_contact_per_body);
		static char scenario_name[64] = "New Scenario v1";
		ImGui::InputText("Name", &scenario_name[0], sizeof(char) * 64);

		static bool use_default_dir = true;
		if (use_default_dir)
		{
			serialiser::sDirectory.Clear();
			serialiser::sDirectory << serialiser::defaulfDirectory;
			if (ImGui::InputText("Directory", serialiser::sDirectory.BufferHead(), sizeof(char) * serialiser::sDirectory.Capacity()))
			{
				serialiser::sDirectory.Clear();
				serialiser::sDirectory << serialiser::defaulfDirectory;
			}
		}
		else
			ImGui::InputText("Directory", serialiser::sDirectory.BufferHead(), sizeof(char) * serialiser::sDirectory.Capacity());

		ImGui::SameLine(); ImGui::Checkbox("Default Dir", &use_default_dir);

		if (mCurrScenario && mPhysicsWorld)
		{
			if (ImGui::Button((vx::StackString<56>("Save: ") << scenario_name).Data()))
			{
				serialiser::Serialise(&mPhysicsWorld->GetBodyManager(), mCamera, scenario_name, serialiser::sDirectory.Data(), "information", mCurrScenario);
			}
		}
		else
			ImGui::TextColored(ImVec4(1, 0, 0, 1), "No Active Scenario or physics world");

		//if (ImGui::Button("Print name"))
		//{
		//	vx::StackString<64> _name;
		//	_name << scenario_name;
		//	VX_LOG_INFO("Name test: ", _name);
		//}
		ImGui::TreePop();
	}
}

void Application::ProgramWindowStateInfoWindow()
{
	if (ImGui::Begin("Program Window State Window", &mPhysicsUIPanels.programWindowStateInfoWindow))
	{
		ImGui::Text("Window Name: %s", mWindow.FullTitle());
		ImGui::Text("Width: %u, Height: %u.\nAspect Ratio: %f",
			(unsigned int)(mWindow.Width()),
			(unsigned int)(mWindow.Height()),
			(float)(mWindow.AspectRatio()));

		ImGui::Text("Cursor: %s", (mWindow.GetLockCursor()) ? "locked" : "unlocked");
		ImGui::Text("VSync: %s", (mWindow.GetVSync()) ? "ON" : "OFF");

		const auto& pos = mWindow.ComputePosition();
		ImGui::Text("position: {x: %f, y: %f}", pos[0], pos[1]);
		const auto& mouse_pos = mWindow.MouseCursorPosition();
		ImGui::Text("Mouse position: {x: %f, y: %f}", mouse_pos[0], mouse_pos[1]);
		const auto& mouse_cursor_dt = Input::GetMouseAxisDt();
		ImGui::Text("Mouse cursor delta: {x: %f, y: %f}", mouse_cursor_dt[0], mouse_cursor_dt[1]);

		//if (mouse_cursor_dt.LengthSq() > 0.0f)
			VX_LOG_DEBUG("mouse delta: ", mouse_cursor_dt);

		ImGui::Text("Minimised: %s\nMaximised: %s",
			(mWindow.Minimised()) ? "true" : "false",
			(mWindow.Maximised()) ? "true" : "false");

		ImGui::Text("Current Monitor Index: %d", mWindow.ComputeWindowCurrentMonitorIdx());

		bool full_screen = mWindow.IsFullScreen();
		if (ImGui::Checkbox("Is full screen", &full_screen))
			mWindow.FullScreen(full_screen);


	}
	ImGui::End();
}

void Application::DebugDrawWindow(bool* p_open)
{
	if (ImGui::Begin("Debug Draw", p_open))
	{
		auto& phy_settings = *mPhysicsWorld->Settings();
		vx::DrawSettings& draw_settings = *phy_settings.drawSettings;
		if (ImGui::TreeNodeEx("Body", EditorUI::kTreeNodeFlags | ImGuiTreeNodeFlags_DefaultOpen))
		{
			EditorUI::Combo("Body Colour mode", draw_settings.bodyColourMode, vx::BodyColourModeLabels);
			ImGui::Checkbox("draw AABB", &draw_settings.drawAABB);
			ImGui::Checkbox("draw OBB", &draw_settings.drawOBB);
			ImGui::Checkbox("draw Bodies as Solid Mesh", &draw_settings.drawBodiesAsSolid);
			EditorUI::SliderFloat("bodies draw Colour Alpha", &draw_settings.bodiesDrawColourAlpha, 0.0f, 1.0f);
			ImGui::Checkbox("draw Bodies Principal Axes", &draw_settings.drawBodiesPrincipalAxes);
			ImGui::Checkbox("draw Bodies Inertia & Momentum", &draw_settings.drawDebugInertia);
			EditorUI::HelpInformation("Principal axes, equilvalent inertia box, angular momentum (L) and velocity (w) vectors");
			ImGui::Checkbox("draw Bodies Motion Velocity", &draw_settings.drawBodiesVelocities);
			ImGui::Checkbox("draw Bodies Mass Text", &draw_settings.drawBodiesMassText);
			ImGui::Checkbox("draw Shape corners", &draw_settings.drawShapeOrientedBoundCorners);
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("World Query", EditorUI::kTreeNodeFlags))
		{
			ImGui::Checkbox("draw Broadphase Walked Nodes", &draw_settings.drawWalkedTreeQuery);
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("Non Contact Constraint", EditorUI::kTreeNodeFlags))
		{
			NonContactConstraintDrawSettings& constraint_draw = draw_settings.nonContactConstraintDrawSettings;
			ImGui::Checkbox("draw constraints", &constraint_draw.drawConstraints);
			EditorUI::SliderFloat("draw anchor size", &constraint_draw.anchorSize, 0.01f, 2.0f);
			ImGui::Checkbox("draw constraint bounds", &constraint_draw.drawConstraintBounds);
			ImGui::Checkbox("draw active bounds", &constraint_draw.drawActiveBounds);
			ImGui::Checkbox("draw velocity solve bounds", &constraint_draw.drawVelocitySolveBounds);
			ImGui::Checkbox("draw position solve bounds", &constraint_draw.drawPositionSolveBounds);
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("Broadphase", EditorUI::kTreeNodeFlags))
		{
			bool _flag = vx::Contains(draw_settings.braodphaseFlags, vx::BroadphaseDrawFlag::LeafNodes) &&
				vx::Contains(draw_settings.braodphaseFlags, vx::BroadphaseDrawFlag::InternalNodes);
			if (ImGui::Checkbox("draw BVH Nodes", &_flag))
				draw_settings.braodphaseFlags ^= vx::BroadphaseDrawFlag::All;
			_flag = vx::Contains(draw_settings.braodphaseFlags, (vx::BroadphaseDrawFlag::LeafNodes | ~vx::BroadphaseDrawFlag::InternalNodes));
			if (ImGui::Checkbox("draw only BVH Leaf Nodes", &_flag))
				draw_settings.braodphaseFlags ^= vx::BroadphaseDrawFlag::LeafNodes;
			ImGui::TreePop();
		}


		if (ImGui::TreeNodeEx("Narrowphase", EditorUI::kTreeNodeFlags))
		{
			ImGui::Checkbox("draw Contacts", &draw_settings.drawContacts);
			ImGui::Checkbox("draw Contacts poitn pentration text", &draw_settings.drawPenetrationText);
			ImGui::SameLine(); EditorUI::SliderFloat("contact size", &draw_settings.drawContactPointSize, 0.01f, 1.5f, "%.2f");
			ImGui::Checkbox("draw Contacts Normals", &draw_settings.drawContactsNormals);
			ImGui::Checkbox("draw Contacts Normals With Penetration", &draw_settings.drawContactsNormalsWithPeneration);
			ImGui::Checkbox("draw Contacts Scale Normal Penetration", &draw_settings.drawContactsScaleNormalPeneration);
			if (draw_settings.drawContactsScaleNormalPeneration)
			{
				ImGui::SameLine();
				EditorUI::SliderFloat("scale", &draw_settings.drawContactNormalSize, 0.5f, 5.0f, "%.2f");
			}
			ImGui::Checkbox("Draw Colliding Pair Ref And Inc", &draw_settings.drawCollidingPairRefAndInc);
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("Solver", EditorUI::kTreeNodeFlags))
		{
			ImGui::Checkbox("draw Contact Constraint Solver TBNs", &draw_settings.drawContactConstraintSolverTBNs);
			ImGui::Checkbox("draw Contact Constraint TBNs with Depth", &draw_settings.scaleAxesWithDepth);
			EditorUI::DragFloat("TBN Scale", &draw_settings.drawContactConstraintSolverTBNsScale, 0.01f);
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("Island", EditorUI::kTreeNodeFlags))
		{
			ImGui::Checkbox("Draw Per Island Constraint Group", &draw_settings.drawPerIslandConstraintGroup);
			ImGui::Checkbox("Draw Per Island Constraint Group with Point", &draw_settings.drawPerIslandConstraintGroupPoint);
			ImGui::Checkbox("Draw Per Island Constraint Group with Plane", &draw_settings.drawPerIslandConstraintGroupPlane);
			ImGui::Checkbox("Draw Per Island Constraint Group Point as Wireframe", &draw_settings.drawPerIslandConstraintGroupPointAsWireframe);
			EditorUI::SliderFloat("Draw Per Island Constraint Group Point Size", &draw_settings.drawPerIslandConstraintGroupPointSize, 0.01f, 4.0f);
			EditorUI::SliderFloat("Draw Per Island Constraint Group Alpha ratio", &draw_settings.drawPerIslandConstraintGroupColourAlpha, 0.0f, 1.0f);
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("COLOUR SCHEME", EditorUI::kTreeNodeFlags))
		{
			EditorUI::ColourEdit4("Dynamic Colour", draw_settings.dynamicColour);
			EditorUI::ColourEdit4("Static Colour", draw_settings.staticColour);
			EditorUI::ColourEdit4("Sleeping Colour", draw_settings.sleepingColour);
			EditorUI::ColourEdit4("Ground Colour", draw_settings.groundColour);
			EditorUI::ColourEdit3("Colliding pair Ref Colour", draw_settings.collidingPairRefColour);
			EditorUI::ColourEdit3("Colliding pair Inc Colour", draw_settings.collidingPairIncColour);
			EditorUI::ColourEdit3("Contact Colour", draw_settings.contactColour);
			EditorUI::ColourEdit3("Contact Wire Colour", draw_settings.contactWireColour);
			EditorUI::ColourEdit3("Contact point colour", draw_settings.drawContactPointColour);
			EditorUI::ColourEdit3("Contact normal colour", draw_settings.drawContactNormalsColour);
			EditorUI::ColourEdit3("Shape corners colour", draw_settings.drawShapeCornersColour);
			EditorUI::ColourEdit3("Body Debug Inertia colour", draw_settings.drawDebugInertiaColour);

			EditorUI::ColourEdit3("Shape Collider Wire Colour", draw_settings.shapeColliderWireColour);
			EditorUI::ColourEdit3("AABB Colour", draw_settings.aabbColour);
			EditorUI::ColourEdit3("bvh Node Colour", draw_settings.bvhNodeColour);
			EditorUI::ColourEdit3("Dynamic-Static Collision", draw_settings.dynamicStaticCollisionColour);
			EditorUI::ColourEdit3("Narrow phase Collision", draw_settings.narrowPhaseColour);
			EditorUI::ColourEdit3("Broad phase Collision", draw_settings.broadPhaseColour);
			EditorUI::ColourEdit3("Neural Collision", draw_settings.neuralPhaseColour);
			EditorUI::ColourEdit3("Linear Velocity Draw Colour", draw_settings.bodyLinearVelocityCol);
			EditorUI::ColourEdit3("Angular Velocity Draw Colour", draw_settings.bodyAngularVelocityCol);

			ImGui::TreePop();
		}
	}
	ImGui::End();
}



void Application::ProfilingCaptureWindow_WIP()
{
	if (mUI.BeginPanel("Profiling Capture Window", &mPhysicsUIPanels.profilingCaptureWindow,
		1600, 500, EditorUI::PanelScreenAnchor::TopLeft, vx::Vec2(0.35f, 0.5f)))
	{
		///quick hack 
		static Scenario* curr_scenario;
		if (curr_scenario != mCurrScenario)
		{
			mProfilingCaptureSettings.name.Clear();
			mProfilingCaptureSettings.name << mCurrScenario->Name();
			curr_scenario = mCurrScenario;
		}

		(ImGui::InputText("Filename", mProfilingCaptureSettings.name.BufferHead(),
			sizeof(char) * mProfilingCaptureSettings.name.Capacity()));
		EditorUI::TextColoured(vx::Colour::sYellow, "Full path: %s {WIP}", mProfilingCaptureSettings.name.Data());

		int v = mProfilingCaptureSettings.captureEveryPhysicsStep;
		if (EditorUI::SliderInt("Capture Every Physics Step", &v, 15, 360))
			mProfilingCaptureSettings.captureEveryPhysicsStep = v;

		ImGui::Separator();
		ImGui::Checkbox("Pause On Complete", &mProfilingCaptureSettings.pauseOnComplete);
		ImGui::Checkbox("Close App On Complete", &mProfilingCaptureSettings.closeAppOnComplete);
		ImGui::Checkbox("Reload Physics Every thread sequence", &mProfilingCaptureSettings.reloadPhysicsEveryThreadSequence);

		if(ImGui::TreeNodeEx("Solver Velocity Work Profile", 
			EditorUI::kTreeNodeFlags | ImGuiTreeNodeFlags_DefaultOpen))
		{
			v = mProfilingCaptureSettings.iterationCountPerSequence;
			EditorUI::SliderInt("Iteration Count Per Sequence", &v, 1, 18);
			mProfilingCaptureSettings.iterationCountPerSequence = v;
			ImGui::SameLine();
			EditorUI::HelpInformation("iteration loops through vel iterations 4, 8, 16, 32, repeat");


			if (ImGui::Button("Trigger New Capture"))
			{
				mProfilingCaptureSettings.triggerNewCapture = true;
				mPhysicsDebugState.triggerReset = true;
				mPhysicsAppSetting.StateStats().paused = false;
			}

			ImGui::Text("Current Thread Sequence: %d", (int)mProfilingCaptureSettings.threadCountSequence);

			const uint32 max_hardware_concurrency = std::thread::hardware_concurrency();
			if (mPhysicsWorld != nullptr && ImGui::BeginTable("", max_hardware_concurrency))
			{

				/// bins
				for (vx::uint32 i = 0; i < max_hardware_concurrency; ++i)
				{
					ImGui::TableSetupColumn((vx::StackString<8>("R") << i).Data());
				}

				ImGui::TableHeadersRow();

				ImGui::TableNextRow();

				const auto& profile = mPhysicsWorld->mVelocitySolveProfile;

				for (vx::uint32 i = 0; i < max_hardware_concurrency; ++i)
				{
					ImGui::TableSetColumnIndex(i);
					ImGui::Text("%d (%f)", profile.total_jacobian_solved[i], float(profile.total_jacobian_solved[i]) / float(profile.sampleCount));
				}

				ImGui::TableNextRow();
				for (vx::uint32 i = 0; i < max_hardware_concurrency; ++i)
				{
					ImGui::TableSetColumnIndex(i);
					ImGui::Text("(%f)", float(profile.total_jacobian_solved[i]) / float(profile.contributionSampleCount[i]));
				}
				ImGui::EndTable();

			}
			ImGui::TreePop();
		}
	}
	ImGui::End();
}

void Application::TempPhysicsSettings(bool* p_open)
{

	if (ImGui::Begin("Physics Settings", p_open))
	{
		auto& phy_settings = *mPhysicsWorld->Settings();
		EditorUI::SliderFloat("Scratch Allocation", &phy_settings.scratchAllocationMiB, 0.0f, 32.0f, "%.1f MiB");

		if (ImGui::TreeNodeEx("COLLISION", EditorUI::kTreeNodeFlags))
		{
			ImGui::Checkbox("Force BVH Rebuild Every step", &phy_settings.collision.forceBVHRebuildEveryStep);
			ImGui::Checkbox("Rebuild BVH SAH", &phy_settings.collision.rebuildSAH);
			if (EditorUI::SliderFloat("Collision Bounds Margin (m)", &phy_settings.collision.boundsMargin, 0.01f, 0.6f))
				mPhysicsWorld->SetBroadphaseNodeBoundThreshold(phy_settings.collision.boundsMargin);
			EditorUI::SliderFloat("Imbalance ratio treshold rebuild", &phy_settings.collision.rebuildBVHimbalanceRatioTreshold, 0.0f, 1.0f);
			ImGui::Checkbox("Debug Box - Box contacts", &phy_settings.drawSettings->drawAABBContactManifoldInFrame);
			ImGui::Checkbox("Debug Box - Box contacts with plane", &phy_settings.drawSettings->drawAABBContactManifoldInFrameWcPlane);
			if (ImGui::TreeNode("Narrowphase Stats"))
			{
				//if(auto& narrow_stats = mPhysicsWorld->GetNarrowphaseStats())
				const auto& narrow_stats = mPhysicsWorld->NarrowphaseStats();

				ImGui::Text("Number of pair received: %d", narrow_stats.numPairReceived);
				ImGui::Text("Number of contact pairs: %d", narrow_stats.numContactPair);
				ImGui::Text("Max attained contact pairs: %d", narrow_stats.maxAttainedContactPair);

				ImGui::TreePop();
			}

			ImGui::TreePop();
		}

		///quick testing other window is get crowded 
		auto Contact_Solver_Win = [&](bool* p_open)
			{
				if (ImGui::Begin("Contact Constraint Solver", p_open))
				{
					auto& solver_stat = mPhysicsWorld->ContactConstraintSolverStats();
					ImGui::Text("Number of Contacts: %d", solver_stat.numContactConstraints);
					ImGui::Text("Number of Persistent Contacts: %d", solver_stat.numPersistentContact);

					ImGui::Text("Total Kinetic Work: %f", solver_stat.totalKineticWork);
					ImGui::Text("Total Step Kinetic Work: %f", solver_stat.totalStepKineticWork);
					ImGui::Text("Max Attained Kinetic Work: %f", solver_stat.maxAttainedKineticWork);

					ImGui::Text("Total Step Work Loss: %f", solver_stat.totalStepWorkLoss);
					ImGui::Text("Total Step Work Gain: %f", solver_stat.totalStepWorkGain);

					ImGui::End();
				}
			};

		static bool open_contact_solver_win = false;
		if (open_contact_solver_win)
			Contact_Solver_Win(&open_contact_solver_win);

		if (ImGui::TreeNodeEx("SOLVER", EditorUI::kTreeNodeFlags))
		{
			ImGui::Checkbox("Enable Solver", &phy_settings.solver.enable);
			ImGui::Checkbox("Enable Contact Solver", &phy_settings.solver.enableContact);
			ImGui::Checkbox("Enable Warm Start", &phy_settings.solver.warmstart);
			EditorUI::SliderInt("Contact Constraint Interations", &phy_settings.solver.velocityIterations, 0, 25);
			EditorUI::SliderInt("Contact Position Interations", &phy_settings.solver.positionIterations, 0, 10);
			int v = (int)phy_settings.solver.restitutionCombineMode;
			if (ImGui::Combo("Restitution Combine Mode", &v, vx::CoefficientCombineModeNames))
			{
				phy_settings.solver.restitutionCombineMode = (vx::CombineMode)v;
				mPhysicsWorld->SetRestitutionCombineMode(phy_settings.solver.restitutionCombineMode);
			}
			v = (int)phy_settings.solver.frictionCombineMode;
			if (ImGui::Combo("Friction Combine Mode", &v, vx::CoefficientCombineModeNames))
			{
				phy_settings.solver.frictionCombineMode = (vx::CombineMode)v;
				mPhysicsWorld->SetFrictionCombineMode(phy_settings.solver.frictionCombineMode);
			}

			ImGui::SliderFloat("Restitution Threshold", &phy_settings.solver.restitutionThreshold, 0.01f, 2.0f);
			ImGui::SliderFloat("Friction Threshold (m/s)", &phy_settings.solver.frictionThreshold, 0.0f, 0.001f, "%.6f");

			if (ImGui::TreeNodeEx("Position Contact Settings", EditorUI::kTreeNodeFlags))
			{
				EditorUI::SliderFloat("Slop", &phy_settings.solver.positionCorrectionSlop, 0, 1, "%.2f");
				EditorUI::SliderFloat("Bias", &phy_settings.solver.baumgarte, 0, 1, "%.1f");
				ImGui::SliderFloat2("Limit",
					&phy_settings.solver.positionCorrectionGlobalLimits[0],
					phy_settings.solver.positionCorrectionGlobalLimits[0] - 0.2f,
					phy_settings.solver.positionCorrectionGlobalLimits[1] + 0.2f, "%.1f");
				ImGui::TreePop();
			}

			ImGui::Checkbox("Contact Constraint Solver Window", &open_contact_solver_win);
			ImGui::TreePop();
		}


		if (ImGui::TreeNodeEx("SLEEPING", EditorUI::kTreeNodeFlags))
		{
			ImGui::Checkbox("Enable Sleeping", &phy_settings.sleeping.enable);
			EditorUI::SliderFloat("Sleep Velocity Threshold", &phy_settings.sleeping.velocityThreshold, 0.0f, 1.0f);
			EditorUI::SliderFloat("Sleep Angular Threshold", &phy_settings.sleeping.angularThreshold, 0.0f, 1.0f);
			EditorUI::SliderFloat("Sleep Time Threshold", &phy_settings.sleeping.timeThreshold, 0.0f, 1.0f);

			ImGui::TreePop();
		}



		static bool in_ms = false;
		//ImGui::Text("Fixed Time Step %f %s.", (in_ms) ? (mPhysicsAppSetting.FixedTimeStep() * to_ms, "ms") : (mPhysicsAppSetting.FixedTimeStep(), "s"));
		ImGui::Text("Fixed Time Step %.3f%s.",
			(in_ms) ? (mPhysicsAppSetting.FixedTimeStep() * 1000) : mPhysicsAppSetting.FixedTimeStep(),
			(in_ms) ? "ms" : "s");
		ImGui::SameLine(); ImGui::Checkbox("In ms", &in_ms);
		static bool format_KiB = true;
		ImGui::Checkbox("Format KiB", &format_KiB);
		float status_kB = (format_KiB) ? 
			float(vx::ToKibibyte(uint32(mPhysicsWorld->GetScratchAllocator()->Usage()))) :
			float(vx::ToMebibyte(vx::uint32(mPhysicsWorld->GetScratchAllocator()->Usage())));

		float size_kB = (format_KiB) ? 
			float(vx::ToKibibyte((uint32)mPhysicsWorld->GetScratchAllocator()->Size())) :
			float(vx::ToMebibyte(vx::uint32(mPhysicsWorld->GetScratchAllocator()->Size())));

		vx::StackString<32> text;
		text << status_kB << "/" << size_kB << ((format_KiB) ? " KiB" : " MiB");
		float ratio = status_kB / size_kB;
		ImGui::ProgressBar(ratio, ImVec2(0.0f, 0.0f), text.Data());
		ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
		ImGui::Text("Scratch Allocation");

#if defined(VX_DEBUG_ALLOCATOR)
		status_kB = (format_KiB) ? vx::ToKibibyte(mPhysicsWorld->GetScratchAllocator()->DebugTotalAlloc()) :
			vx::ToMebibyte(mPhysicsWorld->GetScratchAllocator()->DebugTotalAlloc());
		text.Clear();
		text << status_kB << "/" << size_kB << ((format_KiB) ? " KiB" : " MiB");
		ratio = status_kB / size_kB;
		ImGui::ProgressBar(ratio, ImVec2(0.0f, 0.0f), text.Data());
		ImGui::SameLine(0.0f, ImGui::GetStyle().ItemInnerSpacing.x);
		ImGui::Text("Scratch Total Step Debug Allocation");
#endif // defined VX_DEBUG_ALLOCATOR

		if (ImGui::TreeNodeEx("Physics Frame State", EditorUI::kTreeNodeFlags))
		{
			const PhysicsAppSetting::State& curr_state = mPhysicsAppSetting.StateStats();
			ImGui::Text("Accumulated frame time %.3fs.", curr_state.accumulator);
			ImGui::Text("Frame time %.3fs.", curr_state.frameTime);
			ImGui::Text("Max attained frame time %.3fs.", curr_state.maxAttainedTime);
			ImGui::Text("Substep in frame %d.", curr_state.subSteps);
			ImGui::Text("Max attained substep %d.", curr_state.maxAttainedSubStep);
			ImGui::TreePop();
		}
	}
	ImGui::End();
}




Application::Application(const ApplicationSpecification& app_spec)
{
	std::time_t t = std::time(nullptr);
	std::tm time_info;
///TO-DO Jay extract tohis into a single function
#if defined(VX_PLATFORM_WINDOWS)
		localtime_s(&time_info, &t);
#elif defined(VX_PLATFORM_LINUX)
		localtime_r(&t, &time_info);
#endif


	//int count = std::strftime(mApplicationLaunchTime, sizeof(mApplicationLaunchTime), "%H%M", &time_info);

	std::strftime(mApplicationLaunchTime, sizeof(mApplicationLaunchTime), "%H%M", &time_info);

	VX_LOG_INFO("Launching Application Program, \n\tName: ",
		app_spec.name, "\n\t\tWindow Size: {", 
		app_spec.windowSize[0], ", ", 
		app_spec.windowSize[1], "}\n\t\tDisableBindlessSupport: ", 
		app_spec.disableBindlessSupport ? "True" : "False");

	mAppName = app_spec.name;

	WindowSpecification wind_spec;
	wind_spec.windowSize[0] = app_spec.windowSize[0];
	wind_spec.windowSize[1] = app_spec.windowSize[1];
	wind_spec.windowPos[0] = app_spec.windowPos[0];
	wind_spec.windowPos[1] = app_spec.windowPos[1];
	wind_spec.disableBindlessSupport = app_spec.disableBindlessSupport;
	wind_spec.centerWindow = app_spec.centralisedWindow;
	wind_spec.maximise = app_spec.maximiseWindow;


	ImageData img_data;
	if (!wind_spec.iconPixel)
	{
		TextureFormat format = TextureFormat::RGBA8;
		img_data = TextureLoader::LoadFromFile("Assets/textures/icon48p.png", false, format);
		wind_spec.iconWidth = vx::Clamp((int)img_data.width, 16, 48);
		wind_spec.iconHeight = vx::Clamp((int)img_data.height, 16, 48);
		wind_spec.iconPixel = (unsigned char*)img_data.pixels;
	}



	ImageData cursor_img_data;
	{
		TextureFormat format = TextureFormat::RGBA8;
		cursor_img_data = TextureLoader::LoadFromFile("Assets/textures/camera.png", false, format);
		wind_spec.cursorIconWidth = vx::Clamp((int)cursor_img_data.width, 16, 64);
		wind_spec.cursorIconHeight = vx::Clamp((int)cursor_img_data.height, 16, 64);
		wind_spec.cursorIconPixel = (unsigned char*)cursor_img_data.pixels;
	}




	if (!mWindow.Init(app_spec.name.c_str(), wind_spec, app_spec.launchFullScreen, GetBuildInfoString().c_str()))
		bFailLaunch = true;

	TextureLoader::Free(img_data);
	TextureLoader::Free(cursor_img_data);

	mCustomPhysicsObjs.push_back({ TextureFactory::CreateFromFile("Assets/textures/RagdollPreview.png", true, "Ragdoll"), ScenarioObjectType::Ragdoll });
	mCustomPhysicsObjs.push_back({ TextureFactory::CreateFromFile("Assets/textures/JengaPreview.png", true, "Jenga"), ScenarioObjectType::Jenga });
	mCustomPhysicsObjs.push_back({ TextureFactory::CreateFromFile("Assets/textures/BoxPyramidPreview.png", true, "BoxPyramid"), ScenarioObjectType::BoxPyramid });


	if (!bFailLaunch)
	{
		mRenderer.Initialise(&mWindow);

		mPtrInputEventHandle = &InputSystem::EventHandler::Instance();
		mPtrInputEventHandle->CreateCallbacks(mWindow.BackendWindow_Ptr());


		//mCamera = Camera(vx::Vec3(0.0f, 5.0f, 14.00f), 0.0f, 180.0f, 17.5f, 4.0f);
		mCamera = Camera(vx::Vec3(0.0f, 5.0f, 14.00f), 0.0f, 180.0f, 40.0f, 0.05f);

		
		mRenderer.SetDirectionalLightColour(vx::Colour(vx::Vec3(0.8f)));
		mRenderer.SetDirectionalLightIntensity(0.7f);
		//mRenderer.SetDirectionalLightDir(vx::Vec3(-0.074, -0.519f, 0.852f));
		mRenderer.SetDirectionalLightDir(vx::Vec3(0.398f, -0.581f, -0.710f));

		mDebugGizmos = new DebugGizmosRendererImpl();
		if (!mDebugGizmos->Init(&mWindow))
		{
			delete mDebugGizmos;
			mDebugGizmos = nullptr;
			VX_LOG_WARN("[APP -- {", app_spec.name.c_str(), "}], Failed to initialise debug gizmos renderer");
		}
		//mDebugGizmos->SetLineWidth(4.0f);
		mDebugGizmos->SetLineWidth(2.0f);


		mUI.Initialise(mWindow.BackendWindow_Ptr());

		mProfilingSession = vx::MakeScope<ProfilingSession>();
		//mProfilingSession->EnsureSessionDir();
	}


	/// generate test scenario
	/// later do not allocate mem not yet 
	/// has they could be tens of scenario 
	/// and only one tenth of might be run in session
	mScenarioCatergoies.name = "Scenarios";
	mScenarioCatergoies.scenarios.push_back(vx::MakeScope<SimpleBasicScenario>());
	mScenarioCatergoies.scenarios.push_back(vx::MakeScope<WorldQueriesScenario>());
	mScenarioCatergoies.scenarios.push_back(vx::MakeScope<JointScenario>());
	mScenarioCatergoies.scenarios.push_back(vx::MakeScope<PointConstraintScenario>());
	mScenarioCatergoies.scenarios.push_back(vx::MakeScope<RagdollScenario>());
	mScenarioCatergoies.scenarios.push_back(vx::MakeScope<EmptyScenario>());
	mScenarioCatergoies.scenarios.push_back(vx::MakeScope<RandomSpreadBoxBodiesScenario>());
	mScenarioCatergoies.scenarios.push_back(vx::MakeScope<PendulumScenario>());
	//mScenarioCatergoies.scenarios.push_back(vx::MakeScope<MegaIslandScenario>());
	
	ScenarioCatergory solver_scenarios;
	solver_scenarios.name = "Solvers";
	solver_scenarios.scenarios.push_back(vx::MakeScope<RestitutionScenario>());
	solver_scenarios.scenarios.push_back(vx::MakeScope<FrictionScenario22_5>());
	solver_scenarios.scenarios.push_back(vx::MakeScope<FrictionScenario45>());
	mScenarioCatergoies.catergories.push_back(std::move(solver_scenarios));

	ScenarioCatergory stacking_scenarios;
	stacking_scenarios.name = "Stacking";
	stacking_scenarios.scenarios.push_back(vx::MakeScope<BoxStackScenario>());
	stacking_scenarios.scenarios.push_back(vx::MakeScope<BoxPyramidStackScenario>());
	stacking_scenarios.scenarios.push_back(vx::MakeScope<JengaScenario>());
	mScenarioCatergoies.catergories.push_back(std::move(stacking_scenarios));


	mCurrScenario = mScenarioCatergoies.scenarios.at(0).get();






	///setup scenario and physics world 
	if(mCurrScenario)
	{
		if (!mPhysicsWorldSettings)
			mPhysicsWorldSettings = new vx::PhysicsWorldSettings();

		if (!mPhysicsWorld && !mCurrScenario->PhysicsWorld())
		{
			mPhysicsWorld = CreatePhysicsWorld(mPhysicsWorldSettings);
			SetupScenario(*mCurrScenario);
		}
		else if (!mCurrScenario->PhysicsWorld())
			SetupScenario(*mCurrScenario);

		mPhysicsAppSetting.Pause(true);
		mPhysicsWorldSettings->drawSettings = &mPhysicsDrawSettings;
	}

}

Application::~Application()
{
	//fix ?????, ui crash if programm closes early 
	//

	for (auto& obj : mCustomPhysicsObjs)
		obj.previewTexture->Destroy();

	mUI.Shutdown();
	mRenderer.Destroy();

	const bool capture_end_app = false;
	if(capture_end_app)
	{
		if (mPhysicsWorldSettings)
			mProfilingSession->ExportProfileDataCSV("Vortrix_Complexity_Validation",
				mPhysicsWorldSettings->maxConcurrency, 9, 153535);

		if (mPhysicsWorld)
		{
			//ExportSortedLoadBalancingToCSV(
				//(vx::StackString("LoadBalancing_") << mApplicationLaunchTime << ".csv").Data(),
			mProfilingSession->ExportSortedLoadBalancingToCSVII(std::string("LoadBalancing_") + mApplicationLaunchTime,
				mCurrScenario->Name(), mPhysicsWorld->mVelocitySolveProfile, mPhysicsWorld->GetTaskCoordinator()->MaxConcurrency());

			//ExportSortedLoadBalancingToCSV(
				//(vx::StackString("Test_LoadBalancing_") << mApplicationLaunchTime << ".csv").Data(),
				//mProfilingSession->RelativeDir() + "/Test_LoadBalancing_" + mApplicationLaunchTime + ".csv",
			mProfilingSession->ExportSolverLoadBalancingCSV(std::string("Test_LoadBalancing_") + mApplicationLaunchTime,
				mPhysicsWorld->GetTaskCoordinator()->MaxConcurrency(), mPhysicsWorld->Settings()->solver.velocityIterations,
				mPhysicsWorld->mVelocitySolveProfile,
				std::thread::hardware_concurrency());
		}
	}
	delete mLoadedFromDiskScenario;

	delete mDebugGizmos;
	delete mPhysicsWorldSettings;
	delete mPhysicsWorld;
	delete mParticleWorld;
	mDebugGizmos = nullptr;
	mPhysicsWorld = nullptr;
	VX_LOG_DEBUG("Closing application program...");
	mWindow.Destroy();
	mPtrInputEventHandle = nullptr;

}

void Application::Run()
{
	if (bFailLaunch)
		return;


	//SET_VPHX_PROFILER_GLOBAL_SAMPLE_RATE(60);
	SET_VX_PROFILER_GLOBAL_SAMPLE_RATE(1);
	SET_VX_PROFILER_SAMPLE_INTERVAL_SECONDS(0);
	SET_VX_PROFILER_FILTER(VX_PROFILER_DETERMINISTIC | VX_PROFILER_VARIABLERATE);
	SET_VX_PROFILER_ALLOW_CONSOLE_LOG(false);


	int curr_monitor_idx = mWindow.ComputeWindowCurrentMonitorIdx();
	GLFWmonitor* curr_monitor;
	if (curr_monitor_idx == -1)
		curr_monitor = glfwGetPrimaryMonitor();
	else
	{
		int num_monitors;
		GLFWmonitor** monitors = glfwGetMonitors(&num_monitors);
		curr_monitor = monitors[curr_monitor_idx];
	}

	const GLFWvidmode* mode = glfwGetVideoMode(curr_monitor);

	/// This is an hack to get the rfirst application frame update 
	/// to run at the exact rate, and since the app windows runs 
	/// on the refresh rate (swaping buffer) of the monitor 
	/// so we offset the initial frame time accordingly
	mLastFrameTime = glfwGetTime() - (1.0f / mode->refreshRate);

	//main loop {delta time >> camera 
	while (mWindow.ProgramActive())
	{
		VX_MARK_NEW_FRAME;

		//VX_INFO("================== NEW FRAME ================== ");
		double curr_frame_time = glfwGetTime();
		mFrameDeltaTime = curr_frame_time - mLastFrameTime;
		mLastFrameTime = curr_frame_time;

		/// Event handling
		{
			VX_VARIABLE_PROFILE_SCOPE("Poll and Handling Events");
			if (mPtrInputEventHandle)
				mPtrInputEventHandle->FlushFrameInputs();
			mWindow.PollEvents();
		}

		CheckInputs();


		if (mWindow.Minimised())
			continue;
		
		/// Camera Update
		UpdateCamera(float(mFrameDeltaTime));

		////scale simulation time
		mFrameDeltaTime *= mTimeScale;
		mRenderer.mTime = float(mFrameDeltaTime);

		/// Physics simulation Update
		bool physics_scenario_world = mPhysicsWorld && mCurrScenario;
		bool simulated_physics_world = false;
		if (mPhysicsWorld && mPhysicsAppSetting.AllowStep())
		{

			if (!CheckInputsBlocked())
				PhysicsInteraction();


			//hack to ensure 
			//physiucs has debug draw command to use
			mDebugGizmos->PushDrawCommand(mCamera.ProjMat(mWindow.AspectRatio()), mCamera.ViewMat(), nullptr);
			{

				PhysicsStep(mFrameDeltaTime);
			}
			mDebugGizmos->EndCurrentDrawCommand();

			simulated_physics_world = true;
		}

		if (physics_scenario_world)
		{
			mCurrScenario->PostPhysicsInteract(float(mFrameDeltaTime), simulated_physics_world);
			if(simulated_physics_world)
			{
				VX_PROFILE_SCOPE("Post Physics Step");
				mCurrScenario->PostPhysicsStep(mPhysicsAppSetting.FixedTimeStep());
			}
		}

		//quick 
		if (!mPendingRunScenarios.empty())
		{
			if (mCurrentScenarioDuration > mRunningScenarioDuration)
			{
				(mCurrScenario) ? mCurrScenario->OnClose() : void(0);
				mCurrScenario = mPendingRunScenarios.front();
				mPhysicsDebugState.triggerReset = true;
				mCurrentScenarioDuration = 0.0f;
				////swap to back then pop
				//if (mPendingRunScenarios.size() == 1)
				//{
				//	//mFrameDeltaTime;
				//	mCurrentScenarioDuration += 0.001f;
				//}
				std::swap(mPendingRunScenarios.front(), mPendingRunScenarios.back());
				mPendingRunScenarios.pop_back();
			}
			else
				mCurrentScenarioDuration += float(mFrameDeltaTime);
		}


		OnRenderer();



		/// Physics Reset
		if (mPhysicsDebugState.triggerReset)
			ResetWorld(mPhysicsDebugState.triggerReset);
		if (mPhysicsDebugState.triggerParticleReset)
			ResetParticleWorld(mPhysicsDebugState.triggerParticleReset);


		//========== UI ==========/
		if (mPhysicsUIPanels.enable)
		{
			VX_VARIABLE_PROFILE_SCOPE("App UI Panel Frame");
			OnDrawImGuiOverlays();
			if (mCurrScenario)
			{
				VX_VARIABLE_PROFILE_SCOPE("App Scenario UI Overlay");
				mCurrScenario->OnUI();
			}
			mUI.RenderFrame();
		}

		//========== RESOLVE FRAME ==========/
		{
			VX_VARIABLE_PROFILE_SCOPE("Resolve Application Frame");
			mWindow.SwapBuffer();
		}
	}

}

void Application::ResetWorld(bool& reset_flag)
{
	VX_PROFILE_FUNCTION();

	if (!mPhysicsWorldSettings)
		mPhysicsWorldSettings = new vx::PhysicsWorldSettings();
	//ensure sync 
	*mPhysicsWorldSettings = (mPhysicsWorld && mPhysicsDebugState.keepSettingsOnReset) ?
					*mPhysicsWorld->Settings() : vx::PhysicsWorldSettings();

	if (mPhysicsWorld && mPhysicsDebugState.keepSettingsOnReset)
		*mPhysicsWorldSettings = *mPhysicsWorld->Settings();
	else
	{
		*mPhysicsWorldSettings = vx::PhysicsWorldSettings();
		mPhysicsWorldSettings->drawSettings = &mPhysicsDrawSettings;
	}


	if (mCurrScenario != nullptr)
		mCurrScenario->OnClose();

	delete mPhysicsWorld;
	mPhysicsWorld = CreatePhysicsWorld(mPhysicsWorldSettings);

	if (mCurrScenario != nullptr)
		SetupScenario(*mCurrScenario);
	//else
	//	PhysicsWorld::CreateSimpleWorld(mPhysicsWorld);



	reset_flag = false;
}

vx::PhysicsWorld* Application::CreatePhysicsWorld(vx::PhysicsWorldSettings* setting)
{
	/// note this resets camera, 
	/// but could be overwritten in Scenario if needed
	//ResetCamera();
	mSimSelectedBody.Reset();

	auto world = new PhysicsWorld(setting);

	int _max_bodies, _max_body_pairs, _max_constact_constraints;
	PhysicsWorld::GenerateWorldDefaultConfig(_max_bodies, _max_body_pairs, _max_constact_constraints);
	world->Init(_max_bodies, _max_body_pairs, _max_constact_constraints);

	world->SetContextDebugGizmos(mDebugGizmos);
	return world;
}

void Application::SetupScenario(Scenario& scenario)
{
	scenario.SetCamera(&mCamera);
	scenario.SetDebugGizmos(mDebugGizmos);
	scenario.SetWindow(&mWindow);
	scenario.SetAppEditor(&mUI);
	scenario.Init(mPhysicsWorld);

	vx::StackString<120> new_title(mWindow.BaseTitle());
	new_title << " {" << scenario.Name();
	if (new_title.Length() >= 120)
		VX_ASSERT(false, "want to add option to replace end with }");
	else
		new_title << "} -" << GetBuildInfoString();
	mWindow.ChangeWindowTitle(new_title.Data());
}

void Application::ResetParticleWorld(bool& reset_flag)
{
	VX_PROFILE_FUNCTION();
	delete mParticleWorld;
	mParticleWorld = new Particles::ParticleWorld(Particles::kParticleLimit, Vec3(0.0f, -9.85f, 0.0f));
	Particles::ParticleWorld::CreateSimpleSampleWorld(mParticleWorld);
	reset_flag = false;
}

void Application::PhysicsStep(double /*frame_dt*/)
{
	VX_PROFILE_FUNCTION();

	auto physics_dt = mPhysicsAppSetting.FixedTimeStep();
	PhysicsAppSetting::State& curr_state = mPhysicsAppSetting.StateStats();
	curr_state.accumulator += float(mFrameDeltaTime);
	curr_state.subSteps = 0;

	float frame_total_physics_time = 0.0f;

	bool physics_scenario_world = mPhysicsWorld && mCurrScenario;
	if (physics_scenario_world)
	{
		VX_PROFILE_SCOPE("Pre Physics Step");
		mCurrScenario->PrePhysicsStep(physics_dt);
	}

	{
		VX_PROFILE_SCOPE("Physics-Update", &curr_state.frameTime, false);
		while (curr_state.accumulator >= physics_dt && curr_state.subSteps < mPhysicsAppSetting.mMaxSubStep)
		{
			using Clock = std::chrono::steady_clock;
			auto start = Clock::now();
			if (mPhysicsWorld)
				mPhysicsWorld->StepSimulation(physics_dt);
			if (mParticleWorld)
				mParticleWorld->StepSimulation(physics_dt);

			curr_state.accumulator -= physics_dt;
			curr_state.subSteps++;
			auto end = Clock::now();
			mPhysicsStepDuration = std::chrono::duration<double, std::milli>(end - start).count();

			frame_total_physics_time += float(mPhysicsStepDuration);
			mPhysicsAppSetting.UpdateStepTimeEmaAvg(float(mPhysicsStepDuration));

			CapturePhysicsSubstepVelocitySolverProfile();

			if (frame_total_physics_time > mPhysicsAppSetting.mTimeFrameBudgetMs)
				break;
		}
	}

	//if (physics_scenario_world)
	//{
	//	VX_PROFILE_SCOPE("Post Physics Step");
	//	mCurrScenario->PostPhysicsStep(physics_dt);
	//}



	if (curr_state.frameTime > curr_state.maxAttainedTime)
	{
		VX_LOG_DEBUG("Max Physics time: ", curr_state.frameTime, "ms");
		if (curr_state.frameTime < 30.0f)
			curr_state.maxAttainedTime = curr_state.frameTime;
	}

	curr_state.maxAttainedSubStep = vx::Max(curr_state.maxAttainedSubStep, curr_state.subSteps);
}

void Application::CapturePhysicsSubstepVelocitySolverProfile()
{

	///Profiling
#define VX_OUTPUT_PROFILE 1
#if defined(VX_ENABLE_PROFILING) && VX_OUTPUT_PROFILE

	//constexpr vx::uint32 capture_complexity_every_physics_step = 120;
	//const vx::uint32 physics_step = mPhysicsWorld->Context()->mStepIndex;

	//constexpr std::array<vx::uint32, 4> sweep = {
	//	4, 8, 16, 32,
	//};

	//constexpr std::array<vx::uint32, 12> thread_count = {
	//	//0, 2, 4, 6, 8, 12
	//	//0, 1, 3, 5, 7, 11 // + 1 (main thread
	//	0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 // + 1 (main thread
	//};

	//static uint32 swept = 0;
	//static bool hack_first = true;
	//if (hack_first)
	//{
	//	mPhysicsDebugState.triggerReset = true;
	//	mPhysicsWorldSettings->maxConcurrency = 0;
	//	mPhysicsWorld->Settings()->maxConcurrency = 0;
	//	hack_first = false;
	//	break;
	//}

	//static uint32 thread_count_idx;
	//if (physics_step != 0 && (physics_step % capture_complexity_every_physics_step) == 0)
	//{
	//	const vx::uint32 vel_iteration = mPhysicsWorld->Context()->velocityIterations;
	//	const int constraint_count = mPhysicsWorld->Context()->contactConstraintCount + mPhysicsWorld->Context()->nonContactJacobianRowCount;

	//	vx::StackString<128> log_name("Logs/");
	//	log_name << mCurrScenario->Name() << "-Complexity" << mApplicationLaunchTime << ".csv";
	//	///const vx::uint32 vel_iteration = mPhysicsWorld->Context()->velocityIterations;
	//	ExportProfilingDataToCSV(log_name.Data(), mPhysicsWorld->GetTaskCoordinator()->MaxConcurrency(), vel_iteration, constraint_count);

	//	swept++;

	//	if ((swept % 4) == 0)
	//	{
	//		///reset task coordinator 
	//		vx::TaskCoordinatorMt* t = (vx::TaskCoordinatorMt*)(mPhysicsWorld->GetTaskCoordinator());
	//		t->Quit();
	//		const vx::uint32 max_hardware_concurrency = std::thread::hardware_concurrency() - 1;

	//		thread_count_idx++;
	//		t->BeginThreads(thread_count[thread_count_idx % 12]);
	//		vx::Profiler::ProfilerCollector::Instance().ResetProfiles();
	//		mPhysicsDebugState.triggerReset = true;
	//		mPhysicsWorldSettings->maxConcurrency = thread_count[thread_count_idx % 12];
	//		mPhysicsWorld->Settings()->maxConcurrency = thread_count[thread_count_idx % 12];

	//		if (thread_count_idx > 11)
	//			mWindow.Close();
	//	}
	//}
	//mPhysicsWorld->Settings()->solver.velocityIterations = sweep[swept % 4];


	if (mPhysicsWorld == nullptr)
		return;


	static bool complete_curr_capture = true;

	///this should be called along physicas sub step 
	static vx::uint32 steps = 0;
	static vx::uint32 capturedCount = 0;

	/// this is use to have a session capture index so 
	/// each capture would override previous captures
	static vx::uint32 capture_data_index = 0xffffffff;

	constexpr std::array<vx::uint32, 4> sweep = {
			4, 8, 16, 32,
	};

	if (mProfilingCaptureSettings.triggerNewCapture)
	{
		steps = 0; 
		capturedCount = 0;

		mProfilingCaptureSettings.threadCountSequence = 0;

		complete_curr_capture = false;
		capture_data_index++;
		mProfilingCaptureSettings.triggerNewCapture = false;

		if(mProfilingCaptureSettings.reloadPhysicsEveryThreadSequence)
		{
			mPhysicsDebugState.triggerReset = true;
			mPhysicsWorldSettings->maxConcurrency = 0;
			mPhysicsWorld->Settings()->maxConcurrency = 0;
		
		}

		mPhysicsWorld->Settings()->solver.velocityIterations = sweep[(capturedCount) % sweep.size()];
	}

	if (complete_curr_capture)
		return;

	if (steps > 0 && (steps % mProfilingCaptureSettings.captureEveryPhysicsStep) == 0)
	{
		/// mProfilingCaptureSettings step 
		const vx::uint32 vel_iteration = mPhysicsWorld->Context()->velocityIterations;
		const int constraint_count = mPhysicsWorld->Context()->contactConstraintCount + mPhysicsWorld->Context()->nonContactJacobianRowCount;

		//vx::StackString<128> log_name = mProfilingCaptureSettings.filename;
		//log_name << "-Complexity" << mApplicationLaunchTime << ".csv";
		//ExportProfilingDataToCSV(log_name.Data(), mPhysicsWorld->GetTaskCoordinator()->MaxConcurrency(), vel_iteration, constraint_count);
		mProfilingSession->ExportProfileDataCSV(std::string(mProfilingCaptureSettings.name.Data()) +
			"-sim_step_capture" + std::to_string(capture_data_index),
			mPhysicsWorld->GetTaskCoordinator()->MaxConcurrency(), vel_iteration, constraint_count);
		
		vx::SolverWorkloadStats stats = vx::CollectSolverWorkloadStats(*mPhysicsWorld->Context());
		//ExportProfilingDataToCSV((vx::StackString("Logs/Test_COM_") << mApplicationLaunchTime << ".csv").Data(),
		mProfilingSession->ExportSolverWorkloadCSV(std::string(mProfilingCaptureSettings.name.Data()) + 
			std::string("-solver_workload_capture") + std::to_string(capture_data_index),
			mPhysicsWorld->GetTaskCoordinator()->MaxConcurrency(),
			vel_iteration, stats);

		mProfilingSession->ExportSolverLoadBalancingCSV(std::string(mProfilingCaptureSettings.name.Data()) +
			"-solver_load_balancing_capture" + std::to_string(capture_data_index),
			mPhysicsWorld->GetTaskCoordinator()->MaxConcurrency(), mPhysicsWorld->Settings()->solver.velocityIterations,
			mPhysicsWorld->mVelocitySolveProfile,
			std::thread::hardware_concurrency());

		mPhysicsWorld->mVelocitySolveProfile.ResetAccumulation();

		capturedCount++;

		///update physics world
		//mPhysicsWorld->Settings()->solver.velocityIterations = sweep[(capturedCount) % mProfilingCaptureSettings.iterationCountPerSequence];
		mPhysicsWorld->Settings()->solver.velocityIterations = sweep[(capturedCount) % sweep.size()];

		const vx::uint32 max_hardware_concurrency = std::thread::hardware_concurrency();

		if ((capturedCount % mProfilingCaptureSettings.iterationCountPerSequence) == 0)
		{
			mProfilingCaptureSettings.threadCountSequence++;

			/// complete profiline
			if (mProfilingCaptureSettings.threadCountSequence > max_hardware_concurrency - 1)
			{
				//mPhysicsWorld->Settings()->collision.
				std::string capture_note;
				capture_note.reserve(256);
				capture_note += "Name: " + std::string(mProfilingCaptureSettings.name.Data());
				capture_note += "\nvelocity island constraint workload profile";
				capture_note += "\nMax Concurrency: " + std::to_string(max_hardware_concurrency);
				capture_note += "\nCapture every physics step: " + std::to_string(mProfilingCaptureSettings.captureEveryPhysicsStep);
				capture_note += "\nIteration count per sequence: ";
				for (size_t i = 0; i < mProfilingCaptureSettings.iterationCountPerSequence; ++i)
					capture_note += " " + std::to_string(sweep[i]);

				capture_note += "\n\nHertz: " + std::to_string(1.0f / mPhysicsWorld->Context()->mDeltaTime);

				capture_note += "\n\nEnable Solver: " + std::to_string(mPhysicsWorld->Settings()->solver.enable);
				capture_note += "\nEnable Warm starting: " + std::to_string(mPhysicsWorld->Settings()->solver.warmstart);
				capture_note += "\nPosition iterations: " + std::to_string(mPhysicsWorld->Settings()->solver.positionIterations);

				capture_note += "\n\nEnable Sleeping: " + std::to_string(mPhysicsWorld->Settings()->sleeping.enable);
				capture_note += "\nSleeping time threshold: " + std::to_string(mPhysicsWorld->Settings()->sleeping.timeThreshold);
				capture_note += "\nSleeping velocity threshold: " + std::to_string(mPhysicsWorld->Settings()->sleeping.velocityThreshold);
				capture_note += "\nSleeping angular threshold: " + std::to_string(mPhysicsWorld->Settings()->sleeping.angularThreshold);

				capture_note += "\n\nEnable Large island split: " + std::to_string(mPhysicsWorld->Settings()->splitLargeIsland);
				capture_note += "\nLarge island threshold: " + std::to_string(vx::IslandCoordinator::Splitter::kLargeIslandSpitThreshold);
				capture_note += "\nLarge island batch size: " + std::to_string(vx::IslandCoordinator::Splitter::kBatchSize);

				mProfilingSession->WriteNote(std::string(mProfilingCaptureSettings.name.Data()) +
					"_capture" + std::to_string(capture_data_index) + "_note", capture_note);

				if (mProfilingCaptureSettings.closeAppOnComplete)
					Quit();
				else 
				{
					complete_curr_capture = true;
					if (mProfilingCaptureSettings.pauseOnComplete)
						mPhysicsAppSetting.Pause(true);
				}
			}
			else
			{
				/// reset 
				steps = 0;
				capturedCount = 0;

				///reset task coordinator 
				vx::TaskCoordinatorMt* t = (vx::TaskCoordinatorMt*)(mPhysicsWorld->GetTaskCoordinator());
				t->Quit();

				t->BeginThreads(mProfilingCaptureSettings.threadCountSequence % max_hardware_concurrency);
				vx::Profiler::ProfilerCollector::Instance().ResetProfiles();
				if(mProfilingCaptureSettings.reloadPhysicsEveryThreadSequence)
				{
					mPhysicsDebugState.triggerReset = true;
					mPhysicsWorldSettings->maxConcurrency = mProfilingCaptureSettings.threadCountSequence % max_hardware_concurrency;
					mPhysicsWorld->Settings()->maxConcurrency = mProfilingCaptureSettings.threadCountSequence % max_hardware_concurrency;
				}
				mPhysicsWorld->Settings()->solver.velocityIterations = sweep[0];
			}
		}

	}
	steps++;




#endif // defined(VX_ENABLE_PROFILING) && VX_OUTPUT_PROFILE
}


void EditorCamera(Camera& mCamera, [[maybe_unused]] float dt)
{
	//enum class Mode : uint8
	//{
	//	None,
	//	Orbit,
	//	Pan,
	//	Zoom,
	//	FlyMode
	//};

	//Mode mode = Mode::None;
	if (Input::GetKey(InputKeyCode::MouseMiddleButton))
	{

		vx::Vec3 dir = mCamera.GetRight() * Input::GetMouseAxisFloat(InputAxis::Vertical) +
			mCamera.Up() * Input::GetMouseAxisFloat(InputAxis::Horizontal);
		dir.Normalise();

		mCamera.Translate(dir * 0.5f, dt);
	}

	///fly mode
	if (Input::GetKey(InputKeyCode::MouseRightButton))
	{
		mCamera.Rotate(Input::GetMouseAxisFloat(InputAxis::Vertical), Input::GetMouseAxisFloat(InputAxis::Horizontal));


		if (Input::GetKey(InputKeyCode::A))
			mCamera.Translate(-mCamera.GetRight(), float(dt));
		if (Input::GetKey(InputKeyCode::D))
			mCamera.Translate(mCamera.GetRight(), float(dt));
		if (Input::GetKey(InputKeyCode::W))
			mCamera.Translate(mCamera.Forward(), float(dt));
		if (Input::GetKey(InputKeyCode::S))
			mCamera.Translate(-mCamera.Forward(), float(dt));
		if (Input::GetKey(InputKeyCode::Q))
			mCamera.Translate(-mCamera.Up(), float(dt));
		if (Input::GetKey(InputKeyCode::E))
			mCamera.Translate(mCamera.Up(), float(dt));

		
	}
}

void Application::UpdateCamera(float dt)
{
	if (CheckInputsBlocked())
		return;

	if (mCameraType != CameraType::Free)
	{
		EditorCamera(mCamera, dt);
		return;
	}


	if (mWindow.GetLockCursor())
		mCamera.Rotate(Input::GetMouseAxisFloat(InputAxis::Vertical), Input::GetMouseAxisFloat(InputAxis::Horizontal));


	bool ctr_pressed = Input::GetKey(InputKeyCode::RightControl) || Input::GetKey(InputKeyCode::LeftControl);
	bool alt_pressed = Input::GetKey(InputKeyCode::RightAlt) || Input::GetKey(InputKeyCode::LeftAlt);
	bool shift_pressed = Input::GetKey(InputKeyCode::RightShift) || Input::GetKey(InputKeyCode::LeftShift);

	if (ctr_pressed || alt_pressed || shift_pressed)
		return;


	//inputs
	if (Input::GetKey(InputKeyCode::A))
		mCamera.Translate(-mCamera.GetRight(), float(dt));
	if (Input::GetKey(InputKeyCode::D))
		mCamera.Translate(mCamera.GetRight(), float(dt));
	if (Input::GetKey(InputKeyCode::W))
		mCamera.Translate(mCamera.Forward(), float(dt));
	if (Input::GetKey(InputKeyCode::S))
		mCamera.Translate(-mCamera.Forward(), float(dt));
	if (Input::GetKey(InputKeyCode::Q))
		mCamera.Translate(-mCamera.Up(), float(dt));
	if (Input::GetKey(InputKeyCode::E))
		mCamera.Translate(mCamera.Up(), float(dt));


	//auto p = mCamera.Position();
	//printf("Cam Pos; x: %.2ff, y: %.2ff, z: %.2ff\n", p.x, p.y, p.z);
}

void Application::ResetCamera()
{
	Camera::State cam_state(vx::Vec3(0.0f, 5.0f, 14.00f), 0.0f, 180.0f);
	Camera::Properties cam_props(40.0f, 0.05f);

	mCamera.SetState(cam_state);
	mCamera.SetProperties(cam_props);
}

void Application::CheckInputs()
{
	VX_VARIABLE_PROFILE_FUNCTION();
	

	[[maybe_unused]] bool ui_want_keyboard_text = mUI.UIBlockingCharTextInput();

	bool is_fullscreen = mWindow.IsFullScreen();
	if (Input::GetKeyDown(InputKeyCode::F11))
		mWindow.FullScreen(!is_fullscreen);
	else if (is_fullscreen && Input::GetKeyDown(InputKeyCode::Escape))
		mWindow.FullScreen(false);

	if (Input::GetKeyDown(InputKeyCode::F1))
		mPhysicsUIPanels.appHelpWindow = !mPhysicsUIPanels.appHelpWindow;
	if (Input::GetKeyDown(InputKeyCode::Tab))
		mPhysicsUIPanels.enable = !mPhysicsUIPanels.enable;

	[[maybe_unused]] bool ctr_pressed = Input::GetKey(InputKeyCode::RightControl) || Input::GetKey(InputKeyCode::LeftControl);
	[[maybe_unused]] bool alt_pressed = Input::GetKey(InputKeyCode::RightAlt) || Input::GetKey(InputKeyCode::LeftAlt);
	[[maybe_unused]] bool shift_pressed = Input::GetKey(InputKeyCode::RightShift) || Input::GetKey(InputKeyCode::LeftShift);

	if (ctr_pressed && !ui_want_keyboard_text && Input::GetKeyDown(InputKeyCode::R))
	{
		(mCurrScenario) ? mCurrScenario->OnClose() : void(0);
		mPhysicsDebugState.triggerReset = true;
	}
	if (ctr_pressed && !ui_want_keyboard_text && Input::GetKeyDown(InputKeyCode::N))
		mNewPhyObjectSettings.openWindow = !shift_pressed;

	auto& physics_state = mPhysicsAppSetting.StateStats();
	if ((!ui_want_keyboard_text && Input::GetKeyUp(InputKeyCode::P)) || Input::GetKeyUp(InputKeyCode::Pause))
		physics_state.paused = !physics_state.paused;
		//mPhysicsDebugState.isStepPaused = !mPhysicsDebugState.isStepPaused;

	if (Input::GetKeyUp(InputKeyCode::F10))
		physics_state.multipleStep = (Input::GetKey(InputKeyCode::LeftShift)) ? physics_state.nStep : 1;

	if (ctr_pressed && !ui_want_keyboard_text && Input::GetKeyUp(InputKeyCode::V))
		mWindow.SetVSync(!mWindow.GetVSync());

	if (mCameraType == CameraType::Free && Input::GetMousePressed(InputKeyCode::MouseRightButton))
		mWindow.ToggleLockCursor();

	if (mCameraType == CameraType::Editor && Input::GetKeyDown(InputKeyCode::MouseMiddleButton))
		mWindow.LockCursor(true);
	else if (mCameraType == CameraType::Editor && Input::GetKeyUp(InputKeyCode::MouseMiddleButton))
		mWindow.LockCursor(false);


	if (mCameraType == CameraType::Editor && Input::GetKey(InputKeyCode::MouseRightButton))
		mWindow.UseCameraModeCursorIcon(true);
	else
		mWindow.UseCameraModeCursorIcon(false);
}

bool Application::CheckInputsBlocked()
{
	//when mouse cursoer is not locked & ui want blocking
	return !mWindow.GetLockCursor() && mUI.UIBlockingInput(); 
}

void Application::Quit()
{
	VX_VARIABLE_PROFILE_FUNCTION();
	mWindow.Close();
}

std::string Application::GetBuildInfoString()
{
#if defined(VX_PLATFORM_WINDOWS)
	const char* platform_str = "Windows";

#if defined(VX_COMPILER_CLANG)
	const char* compiler_toolchain_str = "Clang-cl";
#elif defined(VX_COMPILER_MSVC)
	const char* compiler_toolchain_str = "MSVC";
#else
	const char* compiler_toolchain_str = "UnkCompiler";
#endif // defined(VX_COMPILER_CLANG)


#elif defined(VX_PLATFORM_LINUX)
	const char* platform_str = "Linux";

#if defined(VX_COMPILER_CLANG)
	const char* compiler_toolchain_str = "Clang";
#else
	const char* compiler_toolchain_str = "UnkCompiler";
#endif // defined(VX_COMPILER_CLANG)

#endif
	//" - Windows - Clang-cl - DIST"

	return std::string("") + platform_str + "_" + 
		compiler_toolchain_str + "_" + VX_BUILD_STR;
}



void Application::OnRenderer()
{
	VX_VARIABLE_PROFILE_FUNCTION();
	//static float render_time = 0.0f;

	//VPHX_VARIABLE_PROFILE_SCOPE("Render-Begin", &render_time, false);
	{
		VX_VARIABLE_PROFILE_SCOPE("Application Pre Render");
		mRenderer.BeginFrame(&mCamera, mRenderClearColour);

		SubmitRenderObjects();
		if (mPhysicsWorld)
			mPhysicsWorld->OnDrawBodies(&mRenderer, mPhysicsRenderSettings);


		/// debug sampled structure
		if(mPhysicsUIPanels.createNewCustomPhysicsObject)
		{
			for (const auto& pos : mSampleStructure.positions)
			{
				//vx::Mat44 M = vx::Mat44::Translation(pos);
				vx::Quat q = vx::Quat::FromEulerAngle(vx::DegToRad(vx::Vec3::LoadFloat3Raw(mSampleStructure.euler)));
				vx::Mat44 M = vx::Mat44::RotationTranslation(q, pos);


				Vec3 scale = mSampleStructure.halfExtent * 2.0f;
				M = M.MultiplyAffine(Mat44::Scale(scale));

				mRenderer.SubmitCubePrimitive({ nullptr, M, true, true,
						vx::Colour(0.0f, 0.0f, 0.8f, 0.2f), true
					}, vx::RenderInstanceFlags::CastShadow | vx::RenderInstanceFlags::ReceiveShadow);
			}
		}


		if (mNewPhyObjectSettings.showSpawnPreview)
		{
			vx::Vec3 dir = (mNewPhyObjectSettings.spawnFromView) ? mCamera.Forward() : vx::Vec3::Zero();
			const Vec3 pos = (mNewPhyObjectSettings.spawnFromView) ? mCamera.Position() + dir * mNewPhyObjectSettings.offsetFromView : vx::Vec3::Zero();
			vx::Mat44 M = vx::Mat44::Translation(pos);

			vx::RenderInstanceFlags flags = vx::RenderInstanceFlags::None;//vx::RenderInstanceFlags::CastShadow | vx::RenderInstanceFlags::ReceiveShadow;
			vx::Colour col = vx::Colour(0.0f, 0.0f, 0.8f, 0.2f);

			

			if(mNewPhyObjectSettings.bodyShape == vx::ShapeType::Sphere)
			{
				vx::Vec3 scale = vx::Vec3::LoadFloat3Raw(mNewPhyObjectSettings.halfExtents) * 2.0f;
				M = M.MultiplyAffine(Mat44::Scale(scale));

				mRenderer.SubmitSpherePrimitive({ nullptr, M, true, true,
						col, true}, flags);
			}
			else if (mNewPhyObjectSettings.bodyShape == vx::ShapeType::Box)
			{
				vx::Vec3 scale = vx::Vec3::LoadFloat3Raw(mNewPhyObjectSettings.halfExtents) * 2.0f;
				M = M.MultiplyAffine(Mat44::Scale(scale));

				mRenderer.SubmitCubePrimitive({ nullptr, M, true, true,
					col, true }, flags);
			}
			else if (mNewPhyObjectSettings.bodyShape == vx::ShapeType::Capsule)
			{
				vx::Vec3 scale = vx::Vec3::LoadFloat3Raw(mNewPhyObjectSettings.halfExtents) * Vec3(2.0f, 1.0f, 2.0f);
				M = M.MultiplyAffine(Mat44::Scale(scale));

				mRenderer.SubmitCapsulePrimitive({ nullptr, M, true, true,
					col, true }, flags);
			}
			else if (mNewPhyObjectSettings.bodyShape == vx::ShapeType::Plane)
			{
				vx::Vec3 scale = vx::Vec3::LoadFloat3Raw(mNewPhyObjectSettings.halfExtents) * 2.0f;
				M = M.MultiplyAffine(Mat44::Scale(scale));

				mRenderer.SubmitQuadXZPrimitive({ nullptr, M, true, true,
					col, true }, flags);
			}
		}



		if (mCurrScenario != nullptr)
		{
			if (mCurrScenario->mMouseHoveringBody.IsValid())
			{
				const vx::Body& body = mPhysicsWorld->GetBodyManager().GetBody(mCurrScenario->mMouseHoveringBody);

				Vec3 he = body.GetShape()->HalfExtents();
				he = Vec3::Zero();
				(!mPhysicsRenderSettings.useTestDynamicScale) ? mRenderer.DrawText3D((vx::StackString<16>() << mCurrScenario->mMouseHoveringBody.ID()).Data(), body.Position() + he, mPhysicsRenderSettings.textScale, vx::Colour::sWhite, mPhysicsRenderSettings.textAlignment)
					: mRenderer.DrawText3D_DynScale((vx::StackString<16>() << mCurrScenario->mMouseHoveringBody.ID()).Data(), body.Position() + he, mPhysicsRenderSettings.textScale, vx::Colour::sWhite, mPhysicsRenderSettings.textAlignment);
			}
		}


		/// test drawing constraint
		if(mPhysicsWorld && mPhysicsWorld->Settings()->drawSettings->drawPerIslandConstraintGroup)
		{
			DrawCommand* draw_cmd = mDebugGizmos->PushDrawCommand(mCamera.ProjMat(mWindow.AspectRatio()), mCamera.ViewMat(), nullptr);

			using Draw_Sphere_Func = void(vx::DebugGizmosRenderer::*)(const vx::Vec3& center, float radius, vx::Colour col);

			const Draw_Sphere_Func draw_sphere_func = (mPhysicsWorld->Settings()->drawSettings->drawPerIslandConstraintGroupPointAsWireframe == 0) ?
				&vx::DebugGizmosRenderer::DrawSphere : &vx::DebugGizmosRenderer::DrawWireSphere;


			const bool debug_draw_constraint_wc_grp = true;

			if(!debug_draw_constraint_wc_grp)
			{
				for (uint32 island = 0; island < mPhysicsWorld->GetIslandCoordinator()->IslandCount(); ++island)
				{
					vx::IslandCoordinator::IslandRange<vx::uint32> contact_island = mPhysicsWorld->GetIslandCoordinator()->ContactConstraintIndicesIslandRange(island);

					//vx::uint32 curr_body_count = 0;
					for (const vx::uint32* constraint_idx = contact_island.first; constraint_idx < contact_island.last; ++constraint_idx)
					{
						auto* constraint = mPhysicsWorld->ContactConstraintCoordinator()->GetContactConstraint(*constraint_idx);

						vx::RenderInstanceFlags flags = vx::RenderInstanceFlags::CastShadow;
						vx::Vec3 scale = vx::Vec3(0.5f);

						vx::Vec3 pos0 = vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(0).cacheLocalPoint->localPoint0);
						vx::Vec3 pos1 = vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(0).cacheLocalPoint->localPoint1);
						//	vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(0).cacheLocalPoint->localPoint1);


						//points
						for (uint32 i = 1; i < constraint->NumConstraintPoints(); ++i)
						{
							pos0 += vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(i).cacheLocalPoint->localPoint0);
							pos1 += vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(i).cacheLocalPoint->localPoint1);
						}

						if (constraint->NumConstraintPoints() > 0)
						{
							pos0 /= static_cast<const float>(constraint->NumConstraintPoints());
							pos1 /= static_cast<const float>(constraint->NumConstraintPoints());
						}


						const Body& bA = mPhysicsWorld->GetConstraintSolver()->AttemptGetBody(&mPhysicsWorld->GetBodyManager(), constraint->BodyA());
						const Body& bB = mPhysicsWorld->GetConstraintSolver()->AttemptGetBody(&mPhysicsWorld->GetBodyManager(), constraint->BodyB());

						pos0 = bA.Orientation().Rotate(pos0) + bA.Position();
						pos1 = bB.Orientation().Rotate(pos1) + bB.Position();

						vx::Vec3 pos = (pos0 + pos1) * 0.5f;

						vx::Mat44 M = Mat44::RotationTranslation(vx::Quat::Identity(), pos);
						//M =;

						if (mPhysicsWorld->Settings()->drawSettings->drawPerIslandConstraintGroupPoint)
						{
							mRenderer.SubmitSpherePrimitive(
								{ nullptr, M.MultiplyAffine(Mat44::Scale(scale)), true,
									true, vx::Colour::sOrange,  (int(flags & RenderInstanceFlags::UseTexture) == 0) }, flags);
						}

						if (mPhysicsWorld->Settings()->drawSettings->drawPerIslandConstraintGroupPlane)
						{
							vx::Vec3 n = constraint->Normal();
							//vx::Vec3 X_axis = bA.Orientation().RotateAxisX().Dot(n) * bA.GetShape()->HalfExtents();

							//vx::Vec3 axis = vx::Vec3::Cross(vx::Vec3::Up(), n);
							//float angle = vx::ACos(vx::Vec3::Dot(vx::Vec3::Up(), n));
							//vx::Quat q = vx::Quat::FromAxisAngle(axis, angle);

							Vec3 Y = n;
							Vec3 X = n.NormalisedPerpendicular();
							Vec3 Z = X.Cross(Y);

							M.SetAxisX(X);
							M.SetAxisY(Y);
							M.SetAxisZ(Z);
							M.SetTranslation(pos);

							//					M = Mat44::RotationTranslation(q, pos);
							mRenderer.SubmitQuadXZDoubledSidedPrimitive(
								{ nullptr, M.MultiplyAffine(Mat44::Scale(2.0f)), true,
									true, vx::Colour::sOrange,  (int(flags & RenderInstanceFlags::UseTexture) == 0) }, flags);
						}


						//mDebugGizmos->DrawArrow(pos, pos + (n * 3.0f), X, 0.2f, 0.5f, vx::Colour::sOrange);
					}
				}
			}
			else
			{

				///draw with island 
				for (uint32 island = 0; island < mPhysicsWorld->GetIslandCoordinator()->IslandCount(); ++island)
				{
					//could sort with indices

					for (uint32 i = 0; i < vx::IslandCoordinator::Splitter::kMaxBin; ++i)
					{
						vx::IslandCoordinator::IslandRange<vx::uint32> constraint_island_grp = mPhysicsWorld->GetIslandCoordinator()->GetSplitter().ContactConstraintIndicesIslandRange(island, i);

						if (constraint_island_grp.first == nullptr) continue;						
						
						
						//if (!constraint_island_grp.Valid()) continue;

						//for (const uint32* idx = constraint_island_grp.first, *idx_end = constraint_island_grp.first + constraint_island_grp.Size(); idx < idx_end; ++idx)
						for (const uint32* idx = constraint_island_grp.first; idx < constraint_island_grp.last; ++idx)
						{

							uint32 constraint_idx = *idx;

							auto* constraint = mPhysicsWorld->ContactConstraintCoordinator()->GetContactConstraint(constraint_idx);

							vx::Colour constraint_grp_col = vx::Colour::RandomColour(i);
							constraint_grp_col.SetAlpha(mPhysicsWorld->Settings()->drawSettings->drawPerIslandConstraintGroupColourAlpha);

							vx::RenderInstanceFlags flags = vx::RenderInstanceFlags::CastShadow;
							vx::Vec3 scale = vx::Vec3(mPhysicsWorld->Settings()->drawSettings->drawPerIslandConstraintGroupPointSize);

							vx::Vec3 pos0 = vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(0).cacheLocalPoint->localPoint0);
							vx::Vec3 pos1 = vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(0).cacheLocalPoint->localPoint1);
							//	vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(0).cacheLocalPoint->localPoint1);


							//points
							for (uint32 j = 1; j < constraint->NumConstraintPoints(); ++j)
							{
								pos0 += vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(j).cacheLocalPoint->localPoint0);
								pos1 += vx::Vec3::LoadFloat3Raw(constraint->PointConstraint(j).cacheLocalPoint->localPoint1);
							}

							if (constraint->NumConstraintPoints() > 0)
							{
								pos0 /= static_cast<const float>(constraint->NumConstraintPoints());
								pos1 /= static_cast<const float>(constraint->NumConstraintPoints());
							}


							const Body& bA = mPhysicsWorld->GetConstraintSolver()->AttemptGetBody(&mPhysicsWorld->GetBodyManager(), constraint->BodyA());
							const Body& bB = mPhysicsWorld->GetConstraintSolver()->AttemptGetBody(&mPhysicsWorld->GetBodyManager(), constraint->BodyB());

							pos0 = bA.Orientation().Rotate(pos0) + bA.Position();
							pos1 = bB.Orientation().Rotate(pos1) + bB.Position();

							vx::Vec3 pos = (pos0 + pos1) * 0.5f;

							vx::Mat44 M = Mat44::RotationTranslation(vx::Quat::Identity(), pos);
							//M =;


							if(mPhysicsWorld->Settings()->drawSettings->drawPerIslandConstraintGroupPoint)
							{
								//mRenderer.SubmitSpherePrimitive(
								//	{ nullptr, M.MultiplyAffine(Mat44::Scale(scale)), true,
								//		true, constraint_grp_col,  (int(flags & RenderInstanceFlags::UseTexture) == 0) }, flags);

								//mDebugGizmos->DrawSphere(pos, scale.X(), constraint_grp_col);
								//mDebugGizmos->DrawWireSphere(pos, scale.X(), constraint_grp_col);
								(mDebugGizmos->*draw_sphere_func)(pos, scale.X(), constraint_grp_col);
							}

							if(mPhysicsWorld->Settings()->drawSettings->drawPerIslandConstraintGroupPlane)
							{
								vx::Vec3 n = constraint->Normal();
								//vx::Vec3 X_axis = bA.Orientation().RotateAxisX().Dot(n) * bA.GetShape()->HalfExtents();

								//vx::Vec3 axis = vx::Vec3::Cross(vx::Vec3::Up(), n);
								//float angle = vx::ACos(vx::Vec3::Dot(vx::Vec3::Up(), n));
								//vx::Quat q = vx::Quat::FromAxisAngle(axis, angle);

								Vec3 Y = n;
								Vec3 X = n.NormalisedPerpendicular();
								Vec3 Z = X.Cross(Y);

								M.SetAxisX(X);
								M.SetAxisY(Y);
								M.SetAxisZ(Z);
								M.SetTranslation(pos);

								//					M = Mat44::RotationTranslation(q, pos);
								mRenderer.SubmitQuadXZDoubledSidedPrimitive(
									{ nullptr, M.MultiplyAffine(Mat44::Scale(2.0f)), true,
										true, constraint_grp_col,  (int(flags & RenderInstanceFlags::UseTexture) == 0) }, flags);
							
								mDebugGizmos->DrawArrow(pos, pos + (n * 3.0f), X, 0.2f, 0.5f, constraint_grp_col);
							}


						}
					}
				}
			}



			///flush and draw last command
			if (draw_cmd && mDebugGizmos->EndCurrentDrawCommand())
			{
				glBindFramebuffer(GL_FRAMEBUFFER, 0);
				GLCall(glViewport(0, 0, mWindow.Width(), mWindow.Height()));
				//successful end current command
				if (mDebugGizmos->ExecuteDraw(*draw_cmd))
				{
					//remove
					mDebugGizmos->RemoveDrawCommand(*draw_cmd);
				}
			}
		}



	}

	{
		VX_VARIABLE_PROFILE_SCOPE("Application Render Draw");
		mRenderer.ShadowPass();
		mRenderer.DrawPass();
	}


	{
		VX_VARIABLE_PROFILE_SCOPE("Application Pre Debug Gizmos");
		mDebugGizmos->PushDrawCommand(mCamera.ProjMat(mWindow.AspectRatio()), mCamera.ViewMat(), nullptr);

		if (mPhysicsWorld)
			mPhysicsWorld->OnDebugDraw(mDebugGizmos);



		///draw arrow sligthly above body 
		if(mSimSelectedBody.mBody.IsValid())
		{
			auto& body = mPhysicsWorld->GetBodyManager().GetBody(mSimSelectedBody.mBody);
			vx::Vec3 body_up = body.Orientation().RotateAxisY();
			float offset = body.GetShape()->HalfExtents().Y() + 0.5f;
			vx::Vec3 draw_pos = body.Position() + body_up * offset;


			if(mSimSelectedBody.mEditingForce)
			{
				float half_length = 1.5f;
				vx::Vec3 v0 = draw_pos - mSimSelectedBody.mForceDir * half_length;
				vx::Vec3 v1 = draw_pos + mSimSelectedBody.mForceDir * half_length;
				mDebugGizmos->DrawArrowCone(v0, v1, 0.25f, 0.7f, 0.25f, 4, vx::Colour::sBlue);
			}


			vx::OBB obb = OBB(body.GetShape()->LocalBounds(), body.Orientation());
			mDebugGizmos->DrawBox(obb.ComputeCorners(body.Position()), vx::Colour::sOrange);
		}



		if (mPhysicsWorld)
		{
			//vx::Body* bodyA = nullptr;
			// vx::Body* bodyB = nullptr;

			Vec3 rAw;
			Vec3 rBw;
			if(mAppCreateConstraint.body_a.IsValid())
			{
				vx::Body* bodyA = &mPhysicsWorld->GetBodyManager().GetBody(mAppCreateConstraint.body_a);


				Vec3 rA = bodyA->Orientation().Rotate(mAppCreateConstraint.anchor_a);
				rAw = rA + bodyA->Position();

				vx::Colour c = vx::Colour(mAppCreateConstraint.anchorADebugCol.x, mAppCreateConstraint.anchorADebugCol.y, mAppCreateConstraint.anchorADebugCol.z);
				mDebugGizmos->DrawSphere4x4(rAw, mAppCreateConstraint.sphereSize, c);

				if(mAppCreateConstraint.highlightBodies)
				{
					vx::OBB obb = OBB(bodyA->GetShape()->LocalBounds(), bodyA->Orientation());
					mDebugGizmos->DrawBox(obb.ComputeCorners(bodyA->Position()), c);
				}
			}
			if(mAppCreateConstraint.body_b.IsValid())
			{
				vx::Body* bodyB = &mPhysicsWorld->GetBodyManager().GetBody(mAppCreateConstraint.body_b);


				Vec3 rB = bodyB->Orientation().Rotate(mAppCreateConstraint.anchor_b);
				rBw = rB + bodyB->Position();

				vx::Colour c = vx::Colour(mAppCreateConstraint.anchorBDebugCol.x, mAppCreateConstraint.anchorBDebugCol.y, mAppCreateConstraint.anchorBDebugCol.z);
				mDebugGizmos->DrawSphere4x4(rBw, mAppCreateConstraint.sphereSize, c);

				if (mAppCreateConstraint.highlightBodies)
				{
					vx::OBB obb = OBB(bodyB->GetShape()->LocalBounds(), bodyB->Orientation());
					mDebugGizmos->DrawBox(obb.ComputeCorners(bodyB->Position()), c);
				}
			}


			if (mAppCreateConstraint.body_a.IsValid() && mAppCreateConstraint.body_b.IsValid())
			{
				Vec3 disp = rBw - rAw;
				float curr_dist = disp.Length();
				//Vec3 nor = (curr_dist > kEpsilon) ? disp / curr_dist : Vec3::Up();

				Colour line_col = Colour(0.3f);
				if (mAppCreateConstraint.min_dist != mAppCreateConstraint.max_dist)
				{
					if (curr_dist >= mAppCreateConstraint.max_dist)
						line_col = Colour(1.0f, 0.3f, 0.3f);
					else if (curr_dist <= mAppCreateConstraint.min_dist)
						line_col = Colour(0.3f, 0.6f, 1.0f);
				}


				if(mAppCreateConstraint.debugLine)
					mDebugGizmos->DrawLine(rAw, rBw, line_col);

				//if (mAppCreateConstraint.min_dist == mAppCreateConstraint.max_dist)
				//{
				//	mDebugGizmos->DrawLine(rAw, (rAw + (nor * static_cast<float>(mAppCreateConstraint.max_dist * ratio))), Colour(1.0f, 1.0f, 0.0f));
				//	mDebugGizmos->DrawLine(rBw, (rBw + (-nor * static_cast<float>(mAppCreateConstraint.max_dist * (1 - ratio)))), Colour(0.0f, 1.0f, 0.0f));
				//}
			}
		}


		if (mPhysicsRenderSettings.drawWorldAxes)
		{
			vx::Vec3 rt = vx::Vec3::Right() * mPhysicsRenderSettings.worldAxesLength;
			vx::Vec3 up = vx::Vec3::Up() * mPhysicsRenderSettings.worldAxesLength;
			vx::Vec3 fwd = vx::Vec3::Forward() * mPhysicsRenderSettings.worldAxesLength;
			vx::Vec3 c = vx::Vec3::Zero();
			mDebugGizmos->DrawLine(c, c + rt, vx::Colour::sRed);
			mDebugGizmos->DrawLine(c, c + up, vx::Colour::sGreen);
			mDebugGizmos->DrawLine(c, c + fwd, vx::Colour::sBlue);
		}

		if (mParticleWorld)
		{
			mParticleWorld->OnDebug(mDebugGizmos);
			for (const auto& p : mParticleWorld->GetParticles())
				mDebugGizmos->DrawLine(p.mPosition, p.mPosition + p.GetVelocity().Normalise(), vx::Colour(vx::Vec3::Forward()));

		}
		OnApplicationDebugDraw();
	}


	{
		VX_VARIABLE_PROFILE_SCOPE("Application DebugGizmos Draw");
		mDebugGizmos->Flush(mRenderer.GetTestRTPtr());

		//FrameBlitInfo blit_info;
		//blit_info.readFBO = &mRenderer.GetTestRTPtr()->GetFramebuffer();
		//blit_info.srcSize = { 125, 125 };
		////blit_info.dstSize = { (float)mWindow.Width(), (float)mWindow.Height() };
		//blit_info.dstSize = { 125, 125 };
		//blit_info.mask = GL_DEPTH_BUFFER_BIT;
		//Framebuffer::Blit(blit_info);
		//glBindFramebuffer(GL_FRAMEBUFFER, 0);
		////remove

		GLCall(glViewport(0, 0, mWindow.Width(), mWindow.Height()));

		//glDisable(GL_BLEND);
		GLCall(glEnable(GL_DEPTH_TEST));

		mDebugGizmos->ExecuteDraws();
	}

	mRenderer.EndFrame();
}

void Application::OnApplicationDebugDraw()
{
	VX_VARIABLE_PROFILE_FUNCTION();
	if (!mDebugGizmos)return;


	/////////////////////////////////////////////////
	/////////////////////DRAW IMPLUSE APP////////////
	/////////////////////////////////////////////////
#pragma region DRAW IMPLUSE APPILCAION ARROW
	if(mDebugAngularImpulse.draw)
	{
		vx::Colour col(1.0f, 0.0f, 0.0f);
		vx::Vec3 apply_impluse_world_pt = vx::Vec3::LoadFloat3Raw(mDebugAngularImpulse.pointA);

		/// apply_impluse_world_pt (x)
		/// drawing 
		/// 
		/// x <-- ; arrow point to the point x
		/// i.e arrow cone end = x 
		/// start = x - impluse displacement
		/// 
		vx::Vec3 J = vx::Vec3::LoadFloat3Raw(mDebugAngularImpulse.impluse);
		mDebugGizmos->DrawArrowCone(apply_impluse_world_pt - J, apply_impluse_world_pt, 0.2f, 0.5f, 0.2f);
	}
#pragma endregion



	/////////////////////////////////////////////////
	/////////////////////DRAW CROSS HAIR APP////////////
	/////////////////////////////////////////////////
#pragma region DRAW IMPLUSE APPILCAION ARROW
	{
		vx::Colour col = vx::Colour::sRed;
		float half_size = 0.0625f;
		vx::Vec3 c = mCamera.Position() + mCamera.Forward();
		vx::Vec3 _long = mCamera.Up() * half_size;
		mDebugGizmos->DrawLine(c - _long, c + _long, col);
		vx::Vec3 lat = mCamera.GetRight() * half_size;
		mDebugGizmos->DrawLine(c - lat, c + lat, col);
	}
#pragma endregion


#pragma region DRAW CREATE VIEW BASIS
	{
		///lets create a camera that 
		/// face foward 
		vx::Mat44 proj = vx::Perspective(vx::DegToRad(60.0f), 1.0f, 0.1f, 70.0f);
		vx::Mat44 view = vx::ViewMatrixFromBasis(vx::Vec3(0.0f, 0.0f, -2.2f), vx::Vec3::Right(), vx::Vec3::Up(), vx::Vec3::Forward());
		mDebugGizmos->PushDrawCommand(proj, view, mRenderer.GetTestRTPtr());

		//float size = 0.5f;

		vx::Vec3 debug_origin = vx::Vec3::Zero();
		vx::Vec3 fwd = mCamera.Forward();
		vx::Vec3 u = mCamera.Up();
		vx::Vec3 rt = mCamera.GetRight();

		vx::Mat44 view_mat = vx::ViewMatrixFromBasis(debug_origin, rt, u, -fwd);
		mDebugGizmos->DrawBasis(view_mat, 0.1f, 0.2f);
		mDebugGizmos->EndCurrentDrawCommand();
	}
#pragma endregion



	/// DRAW LIGHT DIR AXES
	/// wc DRAW WORLD ALIGN XY DISC
	/// wc DRAW WORLD ALIGN ZY & XZ DISC
	/// wc DRAW WORLD AXES
	/// DRAW LIGHT DIRECTION WITH ARROW AND DISC
	/// DRAW LIGHT DIR AXES
#pragma region DRAW DIRECTIONAL LIGHT DETAILS

	if(mLightDebugProps.enableDraw)
	{
		IRenderTarget* dir_light_debug_rt = mRenderer.GetmDirLightDebugRTPtr();
		dir_light_debug_rt->Bind();
		Colour col = vx::Colour(0.25f, 0.25f, 0.25f);
		glClearColor(col.R(), col.G(), col.B(), col.A());
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		GLCall(glBindFramebuffer(GL_FRAMEBUFFER, 0));
		GLCall(glViewport(0, 0, mWindow.Width(), mWindow.Height()));

		/// MOVE OUT
		/// MOVE OUT
		/// MOVE OUT
		/// MOVE OUT
		static vx::Mat44 proj = vx::Perspective(vx::DegToRad(70.0f), 1.0f, 0.1f, 10.0f);
		static vx::Mat44 view = vx::LookAt(
			vx::Vec3::LoadFloat3Raw(mLightDebugProps.viewPosition),
			vx::Vec3::LoadFloat3Raw(mLightDebugProps.viewTarget), vx::Vec3::Up());

		if (mLightDebugProps.dirty)
		{
			proj = vx::Perspective(vx::DegToRad(70.0f), 1.0f, 0.1f, 10.0f);
			view = vx::LookAt(
				vx::Vec3::LoadFloat3Raw(mLightDebugProps.viewPosition),
				vx::Vec3::LoadFloat3Raw(mLightDebugProps.viewTarget), vx::Vec3::Up());
		}

		//view = vx::LookAt(vx::Vec3(1.0f, 3.4f, -2.6f), vx::Vec3(0.0f, 1.1f, 0.0f), vx::Vec3::Up());

		mDebugGizmos->PushDrawCommand(proj, view, dir_light_debug_rt);
		//mDebugGizmos->PushDrawCommand(mCamera.ProjMat(mWindow.AspectRatio()), mCamera.ViewMat(), nullptr);


		vx::Vec3 light_dir = mRenderer.GetDirectionalLightDir().Normalised();

		/// LIGHT BASIS
		vx::Vec3 forward = -light_dir;
		//vx::Vec3 right = forward.NormalisedPerpendicular();
		vx::Vec3 world_up = Abs(light_dir.Y()) < 0.99f ? vx::Vec3::Up() : vx::Vec3::Right();
		vx::Vec3 right = world_up.Cross(forward).Normalised();
		//vx::Vec3 up = right.Cross(forward).Normalised();


		/// start dynamic draws
		/// later write alogrithm to bake line segments 
		/// into a mesh, to draw per frame which only updates when like direction changes

		/// DRAW WORLD ALIGN XY DISC
		for (float r = mLightDebugProps.halfSize; r > 0; r -= (mLightDebugProps.halfSize / 4))
		{
			//for now, easy modification 
			vx::Vec3 wr = vx::Vec3::Right();
			vx::Vec3 wf = vx::Vec3::Forward();

			mDebugGizmos->DrawWireDisc(mLightDebugProps.worldRefOrigin, r, vx::Colour(vx::Vec3::Up()), wr, wf);
		}
		/// DRAW WORLD ALIGN ZY & XZ DISC
		mDebugGizmos->DrawHalfWireDisc(mLightDebugProps.worldRefOrigin, mLightDebugProps.halfSize, vx::Colour(vx::Vec3::Right()), vx::Vec3::Forward(), vx::Vec3::Up());
		mDebugGizmos->DrawHalfWireDisc(mLightDebugProps.worldRefOrigin, mLightDebugProps.halfSize, vx::Colour(vx::Vec3::Forward()), vx::Vec3::Right(), vx::Vec3::Up());

		/// DRAW WORLD AXES
		mDebugGizmos->DrawArrow(mLightDebugProps.worldRefOrigin, mLightDebugProps.worldRefOrigin + vx::Vec3::Forward() * mLightDebugProps.halfSize, vx::Vec3::Right(), mLightDebugProps.arrowWidth, mLightDebugProps.arrowHeight, vx::Colour(vx::Vec3::Forward()));
		mDebugGizmos->DrawArrow(mLightDebugProps.worldRefOrigin, mLightDebugProps.worldRefOrigin + vx::Vec3::Up() * mLightDebugProps.halfSize, vx::Vec3::Forward(), mLightDebugProps.arrowWidth, mLightDebugProps.arrowHeight, vx::Colour(vx::Vec3::Up()));
		mDebugGizmos->DrawArrow(mLightDebugProps.worldRefOrigin, mLightDebugProps.worldRefOrigin + vx::Vec3::Right() * mLightDebugProps.halfSize, vx::Vec3::Up(), mLightDebugProps.arrowWidth, mLightDebugProps.arrowHeight, vx::Colour(vx::Vec3::Right()));


		///DRAW LIGHT DIRECTION WITH ARROW AND DISC
		vx::Vec3 light_gizmo_origin(mLightDebugProps.worldRefOrigin + (-light_dir * mLightDebugProps.lightGizmosBaseOffset));
		float light_half_size = mLightDebugProps.halfSize - 0.35f;
		//vx::Vec3 abituary = vx::Abs(light_dir.Y()) < 0.99f ? vx::Vec3::Up() :
		//	vx::Abs(light_dir.X()) < 0.99f ? vx::Vec3::Right() :
		//	vx::Vec3::Forward();
		//vx::Vec3 light_dir_2_view = abituary.Cross(light_dir);
		vx::Vec3 light_dir_2_view = mCamera.GetRight();
		if (Abs(light_dir_2_view.Dot(light_dir)) > 0.99f)
			light_dir_2_view = mCamera.Up();
		light_dir_2_view = light_dir_2_view.Reject(light_dir);
		light_dir_2_view.Normalise();
		mDebugGizmos->DrawArrow(light_gizmo_origin - (light_dir * light_half_size), light_gizmo_origin, light_dir_2_view, mLightDebugProps.arrowWidth, mLightDebugProps.arrowHeight, vx::Colour(0.9f, 0.7f, 0.0f));
		//orientation debug disc
		mDebugGizmos->DrawWireDisc(mLightDebugProps.worldRefOrigin, mLightDebugProps.lightGizmosBaseOffset, vx::Colour(vx::Vec3(0.9f, 0.7f, 0.0f)), right, forward);

		//// DRAW LIGHT DIR AXES
		//project order
		// right
		// forward
		// up 
		// 
		// maybe 
		// right
		// up
		// forward
		vx::Vec3 world_basis[3] = {
			vx::Vec3::Right(),
			vx::Vec3::Forward(),
			vx::Vec3::Up(),
		};

		vx::Vec3 last_origin = mLightDebugProps.worldRefOrigin;
		float proj_length = 1.5f;
		//float test_xy = proj_length;
		for (uint32_t i = 0; i < 3; ++i)
		{
			vx::Vec3 proj_vec = -light_dir.Project(world_basis[i]) * proj_length;
			vx::Vec3 next_origin = last_origin + proj_vec;
			mDebugGizmos->DrawLine(last_origin, next_origin, vx::Colour(world_basis[i] * 0.6f));
			last_origin = next_origin;
		}


		mDebugGizmos->EndCurrentDrawCommand();
	}
#pragma endregion


	/// RESET BACK TO DEFAULT
	mDebugGizmos->PushDrawCommand(mCamera.ProjMat(mWindow.AspectRatio()), mCamera.ViewMat(), nullptr);
}

void Application::SubmitRenderObjects()
{
	VX_VARIABLE_PROFILE_FUNCTION();
	//sphere :-> mesh & tranform 
	//sphere :-> mesh & tranform 
	//plane :-> mesh & tranform 

	//ground

	if(!mPhysicsWorld || !mPhysicsWorld->Settings()->drawSettings->drawBodiesAsSolid)
	{
		vx::Mat44 trans = vx::Quat::FromAxisAngle(-vx::Vec3::Right(), vx::DegToRad(90.0f)).GetRotationMat44().ScaledLocal(vx::Vec3(100.0f));
		mRenderer.SubmitQuadPrimitive({ nullptr, trans,
			true, false, vx::Colour(0.7f, 0.7f, 0.7f, 1.0f), false }, vx::RenderInstanceFlags::CastShadow | vx::RenderInstanceFlags::ReceiveShadow);
	}

	//as particle
	if (mParticleWorld)
	{
		auto particles = mParticleWorld->GetParticles();

		for (const auto& p : particles)
		{

			mRenderer.SubmitSpherePrimitive(
				{
					nullptr,
					vx::Mat44::Translation(p.mPosition).ScaledLocal(vx::Vec3(p.GetRadius() * 2.0f)),
					//glm::translate(glm::mat4(1.0f), p.mPosition.AsGLM()) *
					//glm::scale(glm::mat4(1.0f), glm::vec3(p.GetRadius() * 2.0f)),
					true,
					true,
					vx::Colour(0.0f, 1.0f, 0.0f, 1.0f),
					true
				}, vx::RenderInstanceFlags::CastShadow | vx::RenderInstanceFlags::ReceiveShadow);
		}
	}

	//testing 
	if (bShowDebugRotation)
	{
		static vx::Mat44 test_tranform = Mat44::Translation(Vec3(5.0f, 5.0f, 0.0f));
		test_tranform = test_tranform.Multiply(Mat44::RotationX(DegToRad(15.0f) * static_cast<float>(mFrameDeltaTime)) *
			Mat44::RotationY(DegToRad(30.0f) * static_cast<float>(mFrameDeltaTime)) *
			Mat44::RotationZ(DegToRad(60.0f) * static_cast<float>(mFrameDeltaTime)));
		mRenderer.SubmitCubePrimitive(
			{
				nullptr,
				test_tranform,
				true, true,
				vx::Colour(0.0f, 1.0f, 0.0f, 1.0f), true
			}, vx::RenderInstanceFlags::CastShadow | vx::RenderInstanceFlags::ReceiveShadow);
	}
}


void Application::OnExpandDrawScenarioCatergory(const ScenarioCatergory& catergory)
{

	if (ImGui::BeginMenu(catergory.name))
	{

		for (const auto& c : catergory.catergories)
			OnExpandDrawScenarioCatergory(c);

		for (const auto& scenario : catergory.scenarios)
					if (ImGui::MenuItem(scenario->Name()))
					{
						(mCurrScenario) ? mCurrScenario->OnClose() : void(0);
						mCurrScenario = scenario.get();
						mPhysicsDebugState.triggerReset = true;
						mPhysicsAppSetting.StateStats().paused = true;
					}

		ImGui::EndMenu();
	}

}





void Application::OnDrawImGuiOverlays()
{
	VX_VARIABLE_PROFILE_FUNCTION();
	mUI.BeginNewFrame(float(mWindow.Width()), float(mWindow.Height()));

	static bool open_sim_detail_overlay = true;
	static bool open_phy_entt_win = false;
	//static bool open_create_new_body_win = false;
	static bool open_app_win = true;
	static bool open_imgui_demo = false;
	//static bool open_physics_collision_menu = false;
	static bool show_broadphase_insight = false;
	static bool open_phy_bvh_tree_debug = false;


	static bool visualise_debug_draw_win = false;
	static bool physics_settings_window = false;

	static bool renderer_reso_win = false;
	static bool open_profiler_panel = false;
	if (mUI.BeginMainMenu())
	{
		if (ImGui::BeginMenu("Menu"))
		{
			if (ImGui::MenuItem("V-Sync", "Ctrl+V"))
				mWindow.SetVSync(!mWindow.GetVSync());
			ImGui::Separator();

			auto& physics_state = mPhysicsAppSetting.StateStats();
			if (ImGui::MenuItem("Single step simulation", "F10"))
				physics_state.multipleStep = 1;
			EditorUI::SliderInt("N Step", &physics_state.nStep, 1, 20);
			ImGui::SameLine();
			if (ImGui::MenuItem("Multi step simulation", "Shift + F10"))
				physics_state.multipleStep = physics_state.nStep;
			ImGui::Separator();

			if (ImGui::MenuItem((physics_state.paused) ? "Play Simulation" : "Pause Simulation", "P/PAUSE"))
				physics_state.paused = !physics_state.paused;
			ImGui::Checkbox("Keep Physics settings", &mPhysicsDebugState.keepSettingsOnReset);
			if (ImGui::MenuItem("Reset world", "Ctrl + R")) //ResetWorld(b_keep_phy_settings);
				mPhysicsDebugState.triggerReset = true;
			if (ImGui::MenuItem("Reset Particle World"))
				mPhysicsDebugState.triggerParticleReset = true;
			ImGui::Separator();

			if (ImGui::MenuItem("Quit", "Alt+F4"))
				Quit();
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("Edit"))
		{
			if (ImGui::MenuItem("Create New body", "SPACE BAR to spawn")) mNewPhyObjectSettings.openWindow = !mNewPhyObjectSettings.openWindow;
			if (ImGui::MenuItem("Create New Constraints")) mPhysicsUIPanels.createConstraints = !mPhysicsUIPanels.createConstraints;
			if (ImGui::MenuItem("Create New Custom Physics Object")) mPhysicsUIPanels.createNewCustomPhysicsObject = !mPhysicsUIPanels.createNewCustomPhysicsObject;
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("Windows"))
		{
			if (ImGui::MenuItem("Physics Entities")) open_phy_entt_win = !open_phy_entt_win;
			if (ImGui::MenuItem("Active Bodies List")) mPhysicsUIPanels.activeBodiesList = !mPhysicsUIPanels.activeBodiesList;
			if (ImGui::MenuItem("Island Coordinator")) mPhysicsUIPanels.islandCoord = !mPhysicsUIPanels.islandCoord;
			if (ImGui::BeginMenu("Collisions"))
			{
				if (ImGui::MenuItem("BroadPhase Insights")) show_broadphase_insight = !show_broadphase_insight;
				if (ImGui::MenuItem("Physics BVH Tree Visuliser")) open_phy_bvh_tree_debug = !open_phy_bvh_tree_debug;

				ImGui::EndMenu();
			}
			if (ImGui::MenuItem("Simulation Details")) open_sim_detail_overlay = !open_sim_detail_overlay;
			if (ImGui::MenuItem("Solver Body Physics Body")) mPhysicsUIPanels.showSolverBodyPhysicsBodyWindow = !mPhysicsUIPanels.showSolverBodyPhysicsBodyWindow;
			ImGui::MenuItem("Physics Settings Window", nullptr, &physics_settings_window);
			ImGui::Separator();

			ImGui::MenuItem("Application", nullptr, &open_app_win);
			ImGui::MenuItem("Scenarios Inspection", nullptr, &mPhysicsUIPanels.scenariosInspection);
			ImGui::MenuItem("Capture Profiling Data Window WIP", nullptr, &mPhysicsUIPanels.profilingCaptureWindow);
			ImGui::MenuItem("Program Window State Info Window", nullptr, &mPhysicsUIPanels.programWindowStateInfoWindow);

			ImGui::Separator();

			if (ImGui::MenuItem("Create Physics Body")) mNewPhyObjectSettings.openWindow = !mNewPhyObjectSettings.openWindow;
			if (ImGui::MenuItem("Create Constraints")) mPhysicsUIPanels.createConstraints = !mPhysicsUIPanels.createConstraints;
			if (ImGui::MenuItem("Create New Custom Physics Objects")) mPhysicsUIPanels.createNewCustomPhysicsObject = !mPhysicsUIPanels.createNewCustomPhysicsObject;
			if (ImGui::MenuItem("Apply External Effect On Bodies WIP")) mPhysicsUIPanels.applyExternalEffectOnBodies = !mPhysicsUIPanels.applyExternalEffectOnBodies;

			ImGui::Separator();

			ImGui::MenuItem("Help", nullptr, &mPhysicsUIPanels.appHelpWindow);
			ImGui::MenuItem("Show ImGui Demo", nullptr, &open_imgui_demo);

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Scenarios"))
		{
			ImGui::MenuItem("Scenarios Inspection", nullptr, &mPhysicsUIPanels.scenariosInspection);
			ImGui::MenuItem("Load from disk", nullptr, &mPhysicsUIPanels.loadScenarioWindow);
			OnExpandDrawScenarioCatergory(mScenarioCatergoies);

			ImGui::EndMenu();
		}

		if (ImGui::BeginMenu("Visualise"))
		{
			
			vx::DrawSettings& draw_settings = *mPhysicsWorld->Settings()->drawSettings;
			ImGui::MenuItem("AABB", nullptr, &draw_settings.drawAABB);
			ImGui::MenuItem("OBB", nullptr, &draw_settings.drawOBB);
			//ImGui::MenuItem("draw Bodies as Solid Mesh", nullptr, &draw_settings.drawBodiesAsSolid);
			ImGui::MenuItem("Motion Velocities", nullptr, &draw_settings.drawBodiesVelocities);
			ImGui::MenuItem("Masses", nullptr, &draw_settings.drawBodiesMassText);
			ImGui::MenuItem("Inertia & Momentum", nullptr, &draw_settings.drawDebugInertia);
			EditorUI::HelpInformation("Principal axes, equilvalent inertia box, angular momentum (L) and velocity (w) vectors", true);
			{
				EditorUI::ScopePushItemWidth width(150.0f);
				EditorUI::Combo("Colour mode", draw_settings.bodyColourMode, vx::BodyColourModeLabels);
			}

			ImGui::Separator();
			NonContactConstraintDrawSettings& constraint_draw = draw_settings.nonContactConstraintDrawSettings;
			ImGui::MenuItem("Joints", nullptr, &constraint_draw.drawConstraints);

			ImGui::Separator();
			bool _flag = vx::Contains(draw_settings.braodphaseFlags, vx::BroadphaseDrawFlag::LeafNodes) &&
				vx::Contains(draw_settings.braodphaseFlags, vx::BroadphaseDrawFlag::InternalNodes);
			if (ImGui::MenuItem("BVH Nodes", nullptr, &_flag))
				draw_settings.braodphaseFlags ^= vx::BroadphaseDrawFlag::All;
			ImGui::MenuItem("World Queries AABB", nullptr, &draw_settings.drawWalkedTreeQuery);

			ImGui::Separator();
			ImGui::MenuItem("Contacts", nullptr, &draw_settings.drawContacts);
			ImGui::MenuItem("Contact Normals", nullptr, &draw_settings.drawContactsNormals);
			ImGui::MenuItem("Contact Penetration", nullptr, &draw_settings.drawPenetrationText);
			ImGui::MenuItem("Contact TBNs", nullptr, &draw_settings.drawContactConstraintSolverTBNs);


			ImGui::Separator();
			ImGui::MenuItem("Debug Draw Options", nullptr, &visualise_debug_draw_win);

			//ImGui::SeparatorText("Island");
			//ImGui::Checkbox("Draw Per Island Constraint Group", &draw_settings.drawPerIslandConstraintGroup);
			//ImGui::Checkbox("Draw Per Island Constraint Group with Point", &draw_settings.drawPerIslandConstraintGroupPoint);
			//ImGui::Checkbox("Draw Per Island Constraint Group with Plane", &draw_settings.drawPerIslandConstraintGroupPlane);
			//ImGui::Checkbox("Draw Per Island Constraint Group Point as Wireframe", &draw_settings.drawPerIslandConstraintGroupPointAsWireframe);
			//EditorUI::SliderFloat("Draw Per Island Constraint Group Point Size", &draw_settings.drawPerIslandConstraintGroupPointSize, 0.01f, 4.0f);
			//EditorUI::SliderFloat("Draw Per Island Constraint Group Alpha ratio", &draw_settings.drawPerIslandConstraintGroupColourAlpha, 0.0f, 1.0


			//if (ImGui::MenuItem("Render Options"))
			//{
			//	/// Sphere render option
			//	/// Box render option
			//	/// Capsule render option
			//	/// Plane render option
			//	/// Hull??? render option

			//}
		
			ImGui::EndMenu();
		}
		if (ImGui::BeginMenu("Analysis"))
		{
			ImGui::MenuItem("Renderer Resoures", nullptr, &renderer_reso_win);
			ImGui::MenuItem("Profiler", nullptr, &open_profiler_panel);
			ImGui::MenuItem("Capture Profiling Data Window WIP", nullptr, &mPhysicsUIPanels.profilingCaptureWindow);
			ImGui::MenuItem("Island Coordinator", nullptr, &mPhysicsUIPanels.islandCoord);
			ImGui::MenuItem("Active Bodies List", nullptr, &mPhysicsUIPanels.activeBodiesList);
			if (ImGui::BeginMenu("Collisions"))
			{
				ImGui::MenuItem("BroadPhase Insights", nullptr, &show_broadphase_insight);
				ImGui::MenuItem("Physics BVH Tree Visuliser", nullptr, &open_phy_bvh_tree_debug);
				ImGui::EndMenu();
			}
			ImGui::EndMenu();
		}

		if(ImGui::MenuItem("Help"))
			mPhysicsUIPanels.appHelpWindow = !mPhysicsUIPanels.appHelpWindow;
	}
	mUI.EndMainMenu();

	RenderingSettingWindow(nullptr);

	if (mPhysicsUIPanels.appHelpWindow)
		DrawHelpWindow(mPhysicsUIPanels.appHelpWindow);

	if(visualise_debug_draw_win)
		DebugDrawWindow(&visualise_debug_draw_win);

	if (renderer_reso_win)
		DrawUIRendererResourcesPanel(&renderer_reso_win);

	if (physics_settings_window)
		TempPhysicsSettings(&physics_settings_window);

	if(open_profiler_panel)
	{
		if (mUI.BeginPanel("Profiler", &open_profiler_panel, 
			1600, 300, EditorUI::PanelScreenAnchor::BottomLeft, 
			vx::Vec2(3.1f, 1.5f)/ 4.0f, ImGuiWindowFlags_NoTitleBar))
		{
			DrawProfilePanel();
		}
		EditorUI::EndPanel();
	}


	////////////////////////////////////////////
	////////////////////quick test//////////////
	////////////////////////////////////////////
	if(mPhysicsUIPanels.applyExternalEffectOnBodies)
		DrawApplyExternalEffectDynamicBody(&mPhysicsUIPanels.applyExternalEffectOnBodies);

	if(mPhysicsWorld && mPhysicsUIPanels.activeBodiesList)
	{
		if (ImGui::Begin("Active Bodies List", &mPhysicsUIPanels.activeBodiesList))
		{
			BodyID* active_bodies = mPhysicsWorld->ActiveBodies();

			ImGui::Text("Broadphase Pair: %d", mPhysicsWorld->BroadphasePairsCount());
			if (active_bodies)
			{
				vx::StackString<32> text("Num Bodies: ");
				text << mPhysicsWorld->GetBodyManager().BodyCount();
				ImGui::Text("%s", text.Data());
				
				uint32 num_active_bodies = mPhysicsWorld->NumActiveBodies();
				text.Clear();
				text << "Num Active Bodies: " << num_active_bodies;
				ImGui::Text("%s", text.Data());

				text.Clear();
				text << "Active Ratio: " << float(num_active_bodies) / float(mPhysicsWorld->Bodies().size());
				ImGui::Text("%s", text.Data());
				ImGui::Separator();
				for (size_t i = 0; i < (size_t)num_active_bodies; ++i)
				{
					vx::StackString<32> label;
					label << i << ": Body_";
					label << active_bodies[i].ID() <<
						",Idx_" << active_bodies[i].Idx();// <<//;
						//",gen_" << active_bodies[i].Generation();
					ImGui::Text("%s", label.Data());
				}
			}
			else
				ImGui::TextColored(ImVec4(1, 0, 0, 1), "No active bodies");

		}
		ImGui::End();
	}


	////////////////////////////////////////////
	////////////////////quick test//////////////
	////////////////////////////////////////////
	if(mPhysicsUIPanels.scenariosInspection)
	{
		if (mUI.BeginPanel("Scenarions Inspection", &mPhysicsUIPanels.scenariosInspection,
			450, 900, EditorUI::PanelScreenAnchor::TopLeft,
			1.0f / vx::Vec2(4.0f, 2.0f)))
			ScenariosInspectionPanel_Details();
		ImGui::End();
	}
	if (mPhysicsUIPanels.loadScenarioWindow)
		LoadScenarioWindow();
	if(mPhysicsUIPanels.islandCoord)
		PhysicsIslandCoordImGuiWindow();
	
	if(mPhysicsUIPanels.createNewCustomPhysicsObject)
		CreateNewCustomPhysicsObject();

	if(mPhysicsUIPanels.createConstraints)
		CreateConstraintsWindow();

	if(mPhysicsUIPanels.showSolverBodyPhysicsBodyWindow)
		SolverBodyPhysicsBodyWindow();

	if (mPhysicsUIPanels.profilingCaptureWindow)
		ProfilingCaptureWindow_WIP();

	if (mPhysicsUIPanels.programWindowStateInfoWindow)
		ProgramWindowStateInfoWindow();





	if (open_sim_detail_overlay)
	{
		ImGuiWindowFlags global_win_flags = ImGuiWindowFlags_NoBackground;
		global_win_flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoTitleBar;
		if(mUI.BeginPrimaryPanel("##SimDetailPanel", &open_sim_detail_overlay, 360, float(mWindow.Width()),
			EditorUI::PanelScreenAnchor::TopRight, vx::Vec2(1.0f, 1.0f), global_win_flags))
		//if (ImGui::Begin("##SimulationDetailOverlay", &open_sim_detail_overlay, global_win_flags))
		{
			SimulationDetailOverlay();
		}
		mUI.EndPrimaryPanel();
	}

	if (mNewPhyObjectSettings.openWindow) CreateNewPhysicsBodyWindow();

	if (open_phy_entt_win)
	{
		if (ImGui::Begin("Physics Entities", &open_phy_entt_win))
		{
			ImGui::BeginTabBar("#Physics Entities");

			if (ImGui::BeginTabItem("Physics - Bodies"))
			{
				if (mPhysicsWorld)
					mUI.DrawBodiesOverlayItems(mPhysicsWorld->GetBodyManager(), mPhysicsWorld);
				else
					ImGui::Text("Physics World Null!!!");
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("Physics - Constraints"))
			{
				if (mPhysicsWorld)
					mUI.DrawConstraintsOverlayItems(mPhysicsWorld->GetBodyManager(), mPhysicsWorld->NonContactConstraints());
				else
					ImGui::Text("Physics World Null!!!");
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("Physics - Particles"))
			{
				if(mParticleWorld)
					mUI.DrawParticlesOverlayItems(mParticleWorld->GetParticles());
				else
					ImGui::Text("Particle World Null!!!");
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}
		ImGui::End();
	}

	if(open_imgui_demo) ImGui::ShowDemoWindow();



	if(open_app_win)
		ApplicationDetailPanel(&open_app_win);


	if (show_broadphase_insight)
	{
		if (ImGui::Begin("Broadphase Insight -WIP", &show_broadphase_insight))
		{
			if (mPhysicsWorld)
			{
				if (ImGui::TreeNodeEx("Broadphase Stat", EditorUI::kTreeNodeFlags))
				{
					ImGui::Text("Bodies count: %u", static_cast<uint>(mPhysicsWorld->Bodies().size()));
					vx::BVHBroadphase<AABB>* broad_phase;// = mPhysicsWorld->GetBVH_AABB_Broadphase();
					{
						auto* _v = mPhysicsWorld->GetBroadphase();
						if (_v->Type() != vx::BroadphaseType::BVH)
							return;
						broad_phase = reinterpret_cast<vx::BVHBroadphase<AABB>*>(_v);
					}
					if (broad_phase != nullptr)
					{
						auto stat = broad_phase->GetTreeStat().stats;
						ImGui::Text("%s", stat->AsString().Data());
						float balance_due_depth = broad_phase->GetTreeStat().tree->ComputeDepthImbalance();
						ImGui::TextColored(((balance_due_depth < 0.5) ? ImVec4(0.0, 1.0, 0.0, 1.0) :
							((balance_due_depth > 0.8) ? ImVec4(1.0, 0.0, 0.0, 1.0) :
								ImVec4(1.0, 1.0, 0.0, 1.0))), "Imbalance due aver depth %f", balance_due_depth);
						ImGui::Text("Average transversal Jump %f", broad_phase->GetTreeStat().tree->ComputeAverageJump());
					}
					ImGui::TreePop();
				}

				ImGui::Separator();
				if (ImGui::TreeNodeEx("Broadphase Pair", EditorUI::kTreeNodeFlags | ImGuiTreeNodeFlags_DefaultOpen))
				{
					uint32 bp_count = mPhysicsWorld->BroadphasePairsCount();
					ImGui::Text("Pair count: %u", static_cast<uint>(bp_count));
					int idx = 0;
					
					const vx::BodyManager& body_manager = mPhysicsWorld->GetBodyManager();
					const auto* bps = mPhysicsWorld->BroadphasePairsPtr();
					for (const BroadphasePair* bp = bps, *bp_end = bps + bp_count; bp < bp_end; ++bp)
					{
						const auto& p_a = (*bp).a, p_b = (*bp).b;
						ImGui::PushID(idx);
						//ImGui::Text("Pair %d: [%s] with [%s].", idx++, p_a->mDebugName.c_str(), p_b->mDebugName.c_str());
						ImGui::Text("Pair %d: [%s] with [%s].", idx++, 
							body_manager.GetBodyDebugName(p_a->ID()),
							body_manager.GetBodyDebugName(p_b->ID()));
						ImGui::PopID();
					}
					ImGui::TreePop();
				}
			}
			else
				ImGui::Text("Physics World is null!!!");
		}
		ImGui::End();
	}


	if (open_phy_bvh_tree_debug && mPhysicsWorld && mPhysicsWorld->GetBroadphase()) DrawBVHNodesOverlay(open_phy_bvh_tree_debug);
}

void Application::OnDrawBodiesOverlays()
{






	if (ImGui::Begin("Rigibodies"))
	{
		auto& physics_bodies = mPhysicsWorld->Bodies();
		for (auto& body : physics_bodies)
		{
			ImGui::PushID(&body);
			vx::Mat44 tranform = body.ComputeWorldTransform();
			//Vec3 pos = tranform[3];
			Vec3 pos = tranform.GetTranslation();
			if (ImGui::DragFloat3("mPosition", &pos[0], 0.1f))
			//if (ImGui::DragFloat3("mPosition", &tranform.GetTranslation()[0], 0.1f))
			{
				tranform.SetTranslation(pos);
				body.SetWorldTransform(tranform);
			}

			//ImGui::Text("mAcceleration: %s", particle.mAcceleration.ToString().c_str());
			//ImGui::Text("mAccumulatedForce: %s", particle.mAccumlatedForce.ToString().c_str());
			//ImGui::Text("mVelocity: %s", particle.mVelocity.ToString().c_str());


			//ImGui::SliderFloat("mDamping", &particle.mDamping, 0.0f, 1.0f);
			//ImGui::SliderFloat("mMass", &particle.mMass, 0.0f, 200.0f, "%.1f");
			//ImGui::SliderFloat("mRadius", &particle.mRadius, 0.0f, 1.0f);
			ImGui::PopID();
		}
	}
	ImGui::End();

}

//void Application::DrawProfileOverlay()
//{
//#ifdef VPHX_ENABLE_PROFILING
//	auto& profiles = VPHX::Profiler::ProfilerCollector::Instance().GetProfiles();
//
//	if (ImGui::Begin("Physics Profiler"))
//	{
//		for (auto& [name, data] : profiles)
//		{
//			ImVec4 col = data.avgMs < 0.1 ? ImVec4(0, 1, 0, 1)
//				: data.avgMs < 0.5 ? ImVec4(1, 1, 0, 1)
//				: ImVec4(1, 0, 0, 1);
//
//			ImGui::TextColored(col, "%-40s last: %.3f avg: %.3f max: %.3f (samples: %llu)",
//				name.data(), data.lastMs,
//				data.avgMs, data.maxMs, data.samples);
//		}
//	}
//	ImGui::End();
//#endif // VPHX_ENABLE_PROFILING
//
//}

//
//void Application::DrawProfileOverlay()
//{
//#ifdef VPHX_ENABLE_PROFILING
//
//	if (ImGui::Begin("Physics Profiler"))
//	{
//		static std::unordered_map<std::string_view, std::vector<float>> profile_samples;
//		static int frame_idx = 0;
//		constexpr int k_max_samples = 200;
//
//		auto& profiles = VPHX::Profiler::ProfilerCollector::Instance().GetProfiles();
//		for (auto& [name, data] : profiles)
//		{
//			//ImVec4 col = data.avgMs < 0.1 ? ImVec4(0, 1, 0, 1)
//			//	: data.avgMs < 0.5 ? ImVec4(1, 1, 0, 1)
//			//	: ImVec4(1, 0, 0, 1);
//
//			//ImGui::TextColored(col, "%-40s last: %.3f avg: %.3f max: %.3f (samples: %llu)",
//			//	name.data(), data.lastMs,
//			//	data.avgMs, data.maxMs, data.samples);
//
//			auto& samples = profile_samples[name];
//			if (samples.size() < k_max_samples)
//				samples.resize(k_max_samples, 0.0f);
//
//			samples[frame_idx] = data.lastMs;
//		}
//
//		ImGui::SeparatorText("Perfomance Graph");
//		ImDrawList* draw_list = ImGui::GetWindowDrawList();
//		ImVec2 p = ImGui::GetCursorScreenPos();
//		ImVec2 size = ImGui::GetContentRegionAvail();
//
//		float padding = 20.0f;
//		ImVec2 graph_pos = ImVec2(p.x + padding, p.y + padding);
//		ImVec2 graph_size = ImVec2(size.x - padding * 2.0f, size.y - padding * 2.0f);
//
//		auto add_im_vec2 = [](const ImVec2& a, const ImVec2& b) {
//			ImVec2 result = a;
//			result.x += b.x;
//			result.y += b.y;
//			return result;
//			};
//
//		//draw a background
//		//draw_list->AddRectFilled(p, ImVec2(p.x + size.x, p.y + size.y), IM_COL32(30, 30, 30, 255));
//		draw_list->AddRectFilled(graph_pos, add_im_vec2(graph_pos, graph_size), IM_COL32(20, 20, 20, 255));
//		float right_label_padding = 100.0f;
//		graph_size.x -= right_label_padding;
//		draw_list->AddRect(graph_pos, add_im_vec2(graph_pos, graph_size), IM_COL32(80, 80, 80, 255));
//
//		//Plot each profile as a line with its own colour
//		int colour_idx = 0;
//		for (auto& [name, samples] : profile_samples)
//		{
//			ImU32 col = ImColor::HSV(float(colour_idx++) / float(profile_samples.size()), 0.8f, 0.9f);
//			for (int i = 1; i < k_max_samples; i++)
//			{
//				float x0 = p.x + (float)(i - 1) / (k_max_samples - 1) * graph_size.x;
//				float x1 = p.x + (float)(i) / (k_max_samples - 1) * graph_size.x;
//				float y0 = p.y + graph_size.y -  samples[(frame_idx + i - 1) % k_max_samples] * 100.0f;
//				float y1 = p.y + graph_size.y -  samples[(frame_idx + i) % k_max_samples] * 100.0f;
//				draw_list->AddLine(ImVec2(x0, y0), ImVec2(x1, y1), col);
//
//				int last_index = (frame_idx + k_max_samples - 1) % k_max_samples;
//				float x_lable = p.x + graph_size.x + 5.0f;
//				float y_lable = p.y + graph_size.y - samples[last_index] * 100.0f;
//				ImVec2 text_pos(x_lable, y_lable - ImGui::GetTextLineHeight() * 0.5f);
//				draw_list->AddText(ImGui::GetFont(), ImGui::GetFontSize(), text_pos, col, name.data());
//				draw_list->AddCircleFilled(ImVec2(p.x + graph_size.x, y_lable), 3.0f, col);
//			}
//		}
//
//		ImGui::Dummy(graph_size); //Advance cursor
//		frame_idx = (frame_idx + 1) % k_max_samples;
//	}
//	ImGui::End();
//#endif // VPHX_ENABLE_PROFILING
//
//}

void Application::SimulationDetailOverlay()
{
	if (!mPhysicsWorld)
		return;

	EditorUI::TextColoured(EditorUI::kAccent, "Sim:");

	//i.e ~0.03 at 60hz for stable time display interpolation
	//const float alpha = mFrameDeltaTime / (0.5f + mFrameDeltaTime);
	const float alpha = 1.0f - std::exp(-static_cast<float>(mFrameDeltaTime) / 0.5f);

	const float curr_frame_time_ms = static_cast<float>(mFrameDeltaTime) * 1000;
	static float smooth_frame_time_ms = curr_frame_time_ms;
	smooth_frame_time_ms = vx::Lerp(smooth_frame_time_ms, curr_frame_time_ms, alpha);

	const float phys_time_ms = mPhysicsAppSetting.StateStats().frameTimeEmaAvgMs;
	thread_local static float smooth_phys_time_ms = phys_time_ms;
	smooth_phys_time_ms = vx::Lerp(smooth_phys_time_ms, phys_time_ms, alpha);
	ImGui::TextColored(ImVec4(0.0f, 0.72f, 0.0f, 0.85f), "App: %.1f ms | Physics: %.1f ms", smooth_frame_time_ms, phys_time_ms);

	auto& phy_settings = *mPhysicsWorld->Settings();
	vx::uint32 curr_thread_count = mPhysicsWorld->GetTaskCoordinator()->MaxConcurrency();
	ImGui::Text("Physics Max Concurrency: %d", curr_thread_count);
	ImGui::Text("Steps: %u", (vx::uint32)mPhysicsWorld->Context()->mStepIndex);
	ImGui::Separator();

	static int freq_idx = (int)std::log2((float)mPhysicsAppSetting.Rate() / 30.0f);
	{
		EditorUI::ScopePushItemWidth item_width = EditorUI::kSliderWidth;
		if (ImGui::Combo("Physics Freq (Hz)", &freq_idx, "30 Hz\0""60 Hz\0""120 Hz\0""240 Hz\0"))
			mPhysicsAppSetting.SetFrequency((30 * (1 << freq_idx)));
	}
	const int max_threads = std::thread::hardware_concurrency();
	EditorUI::SliderInt("Max Concurrency", &phy_settings.maxConcurrency, 1, max_threads);
	if ((int)curr_thread_count != phy_settings.maxConcurrency && !(phy_settings.maxConcurrency == -1 && (int)curr_thread_count == max_threads))
		EditorUI::TextColourWrapped(vx::Colour::sRed, "Task Coordinator, thread count miss match reset physics world");

	auto& physics_state = mPhysicsAppSetting.StateStats();
	EditorUI::SliderInt("N Step", &physics_state.nStep, 1, 20);
	vx::StackString<16> button_text("Step ");
	button_text << physics_state.nStep;
	///std::string button_text = "Step " + std::to_string(physics_state.nStep);
	ImGui::SameLine(); if (ImGui::Button(button_text.Data())) physics_state.multipleStep = physics_state.nStep;

	if (ImGui::Button((physics_state.paused) ? "Resume (Paused)" : "Pause (Running)"))
		physics_state.paused = !physics_state.paused;
	ImGui::SameLine();
	if (ImGui::Button("Restart"))
	{
		phy_settings.maxConcurrency--;/// TO-DO: current max setup of max concurrency represent num of worker thread excluding main thread
		mPhysicsDebugState.triggerReset = true;
	}

	ImGui::Separator();
	ImGui::DragFloat3("Gravity", &phy_settings.gravity[0]);
	EditorUI::SliderFloat("Gravity Scale", &phy_settings.gravityScale, 0.0f, 1.0f, "%.2f");
	ImGui::Separator();

	ImGui::Checkbox("Enable Sleeping", &phy_settings.sleeping.enable);
	ImGui::Checkbox("Enable Solver", &phy_settings.solver.enable);
	ImGui::Checkbox("Enable Contact Solver", &phy_settings.solver.enableContact);
	ImGui::Checkbox("Enable Warm Start", &phy_settings.solver.warmstart);
	EditorUI::SliderInt("Velocity Iterations", &phy_settings.solver.velocityIterations, 0, 25);
	EditorUI::SliderInt("Position Iterations", &phy_settings.solver.positionIterations, 0, 10);
	ImGui::Checkbox("Split large Islands", &phy_settings.splitLargeIsland);



	if (ImGui::TreeNodeEx("Selected Body", EditorUI::kTreeNodeFlags))
	{

		static vx::BodyID selected_body;
		static vx::PhysicsWorld* track_physics_addr = mPhysicsWorld;
		/// TO-DO: physics world miss match,
		if (track_physics_addr != mPhysicsWorld)
			mSimSelectedBody.Reset();
		if (mCurrScenario && mCurrScenario->mMouseHoveringBody.IsValid())
		{
			track_physics_addr = mPhysicsWorld;
			EditorUI::TextColourWrapped(vx::Colour::sYellow, 
				"Using mouse hover to capture bodies, with Ctrl + A. Current Hovered Body: %d", 
				mCurrScenario->mMouseHoveringBody.ID());

			bool ctr_pressed = Input::GetKey(InputKeyCode::RightControl) || Input::GetKey(InputKeyCode::LeftControl);
			if (ctr_pressed && !mUI.UIBlockingCharTextInput() && Input::GetKey(InputKeyCode::A))
				selected_body = mCurrScenario->mMouseHoveringBody;
		}
		else
			EditorUI::TextColourWrapped(vx::Colour::sYellow, "Using mouse hover to capture bodies, with Ctrl + A");
		mSimSelectedBody.mBody = selected_body;
		ImGui::Separator();

		if (!selected_body.IsValid())
			EditorUI::TextColoured(vx::Colour::sRed, "No Selected Body, Use Mouse hover + Ctrl + A");
		else
			mUI.DrawBodyOverlayDetails(selected_body, mPhysicsWorld);

		if (ImGui::TreeNodeEx("Apply Force/Impluse", EditorUI::kTreeNodeFlags))
		{
			static InputKeyCode key_code = InputKeyCode::KP_2;
			int v = (int)InputSystem::KeyCodeToIndex(key_code);
			if (ImGui::Combo("Keycodes", &v, InputSystem::IKeyCodeNamesChar.data(), (int)InputSystem::IKeyCodeNamesChar.size()))
				key_code = InputSystem::KeyIndexToCode(InputKeyIndex(v));

			ImGui::Text("Use Ctrl + %s, to apply force", InputSystem::IKeyCodeNames[v].data());

			ImGui::Text("Use Ctrl + ");
			ImGui::SameLine();
			int apply_impulse_keyidx = (int)InputSystem::KeyCodeToIndex(InputKeyCode::B);
			ImGui::Combo("for Impulse", &apply_impulse_keyidx, InputSystem::IKeyCodeNamesChar.data(), (int)InputSystem::IKeyCodeNamesChar.size());
			ImGui::Text("Use Ctrl + ");
			ImGui::SameLine();
			int apply_force_keyidx = (int)InputSystem::KeyCodeToIndex(InputKeyCode::M);
			ImGui::Combo("for Force", &apply_force_keyidx, InputSystem::IKeyCodeNamesChar.data(), (int)InputSystem::IKeyCodeNamesChar.size());


			ImGui::Separator();

			ImGui::Text("Body A: %d", selected_body.ID());

			bool ctr_pressed = Input::GetKey(InputKeyCode::RightControl) || Input::GetKey(InputKeyCode::LeftControl);

			if (selected_body.IsValid())
			{
				static vx::Vec3 apply_dir = -vx::Vec3::Forward();

				ImGui::SliderFloat3("Dir", &apply_dir[0], -1.0f, 1.0f);
				if (ImGui::DragFloat3("Dir", &apply_dir[0], 0.1f, -1.0f, 1.0f))
					apply_dir = vx::Vec3::Clamp(apply_dir, vx::Vec3(-1.0f), vx::Vec3(1.0f));
				static bool use_body_frame_forward = false;
				ImGui::Checkbox("Use Body Frame Forward", &use_body_frame_forward);
				static bool invert_fwd = false;
				ImGui::Checkbox("Invert forward", &invert_fwd);

				ImGui::Spacing();

				if (use_body_frame_forward)
				{
					auto& body = mPhysicsWorld->GetBodyManager().GetBody(selected_body);
					vx::Vec3 body_fwd = (invert_fwd) ? -body.Orientation().RotateAxisZ() : body.Orientation().RotateAxisZ();

					apply_dir = body_fwd;

					char buff[64];
					body_fwd.ToChar(buff, 64);
					ImGui::Text("Body Frame Forward: %s", buff);
				}

				mSimSelectedBody.mForceDir = apply_dir;
				mSimSelectedBody.mEditingForce = true;

				static float impulse = 1000.0f;
				ImGui::DragFloat("Impluse", &impulse);
				if (ImGui::Button("Apply Linear Impluse"))
					mPhysicsWorld->ApplyImpulse(selected_body, apply_dir * impulse);
				ImGui::SameLine();
				EditorUI::HelpInformation("Good use case: bullet impact, explosions, jumping, jolt body, knockback");

				ImGui::Separator();
				static float force = 1000.0f * 40.0f;

				ImGui::PushID(&force);
				ImGui::DragFloat("Force", &force);
				ImGui::SameLine();
				EditorUI::HelpInformation("Good use case: thrusters, pushing etc");
				if (ImGui::Button("Add force"))
					mPhysicsWorld->AddForce(selected_body, apply_dir * force);
				ImGui::PopID();


				if (ctr_pressed)
				{
					if (Input::GetKey(InputSystem::KeyIndexToCode(InputKeyIndex(apply_impulse_keyidx))))
						mPhysicsWorld->ApplyImpulse(selected_body, apply_dir * impulse);


					if (Input::GetKey(InputSystem::KeyIndexToCode(InputKeyIndex(apply_force_keyidx))))
						mPhysicsWorld->AddForce(selected_body, apply_dir * force);
				}
			}
			ImGui::TreePop();
		}
		else
		{
			mSimSelectedBody.mEditingForce = true;
			mSimSelectedBody.mForceDir.ToZero();
		}

		ImGui::TreePop();
	}
}

void Application::ApplicationDetailPanel(bool* p_open)
{
	vx::Vec2 pos;
	vx::Vec2 size;


	mUI.ResolvePanelPosSize(450, 900, pos, size, EditorUI::PanelScreenAnchor::TopLeft, 1.0f / vx::Vec2(4.0f, 2.0f));
	ImGui::SetNextWindowPos(ImVec2(pos[0], pos[1]), ImGuiCond_Appearing);
	ImGui::SetNextWindowSize(ImVec2(size[0], size[1]), ImGuiCond_Appearing);

	if (ImGui::Begin("Application", p_open))
	{
		//static bool in_ms = false;
		ImGui::Text("V-Sync: %s", (mWindow.GetVSync() ? "True" : "False"));
		ImGui::Text("%.2f ms", (float)mFrameDeltaTime * 1000);
		EditorUI::SliderFloat("Time Scale", &mTimeScale, 0.0f, 1.0f);
		//TO-DO: REMOVE LATER 
		EditorUI::SliderInt("Max Physics Sub steps", &mPhysicsAppSetting.mMaxSubStep, 1, 8);
		ImGui::SameLine(); EditorUI::HelpInformation("For physics sub step within application frame");
		EditorUI::DragFloat("Max Physics Time budget (ms)", &mPhysicsAppSetting.mTimeFrameBudgetMs);
		if (ImGui::TreeNodeEx("Physics Frame State", EditorUI::kTreeNodeFlags))
		{
			const PhysicsAppSetting::State& curr_state = mPhysicsAppSetting.StateStats();
			///capture time 
			static float accum_time = 0.0f;
			static float accum_diff = 0.0f;
			accum_diff = accum_diff * 0.9f + (curr_state.accumulator - accum_time) * 0.1f;
			
			//accum_time = curr_state.accumulator;
			///display emwa
			accum_time = accum_time * 0.9f + curr_state.accumulator * 0.1f;
			EditorUI::TextColoured(
				(accum_time > 2.0f) ? vx::Colour::sRed : vx::Colour::sGreen,
				"Accumulated/Pending time %.2f (%s%.2f)", accum_time,
				((accum_diff > 0.0f)?"+":""), accum_diff
			);

			ImGui::Text("Substep in frame %d.", curr_state.subSteps);
			ImGui::Separator();
			ImGui::Text("Max attained frame time %.3fs.", curr_state.maxAttainedTime);
			ImGui::Text("Max attained substep %d.", curr_state.maxAttainedSubStep);
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("Camera", EditorUI::kTreeNodeFlags))
		{
			ImGui::PushID(&mCamera);

			EditorUI::Combo("Camera Mode Type", mCameraType, kCameraTypesNames);
			
			const auto& cam_state = mCamera.GetState();
			ImGui::Text("Position: %s", cam_state.position.ToString().c_str());
			ImGui::Text("Orientation: %s", cam_state.orientation.ToString().c_str());
			ImGui::Text("Forward: %s", cam_state.forward.ToString().c_str());
			ImGui::Text("Up: %s", cam_state.up.ToString().c_str());
			ImGui::Text("Right: %s", mCamera.GetRight().ToString().c_str());
			ImGui::Text("Pitch: %f", cam_state.pitch);
			
			ImGui::Separator();

			auto& cam_props = mCamera.GetProperties();
			EditorUI::SliderFloat("FovY", &cam_props.fovY, 0.0f, 120.0f, "%.f");
			static float clipping_plane_prop_speed = 0.05f;
			if (EditorUI::DragFloat("Near", &cam_props.zNear, clipping_plane_prop_speed, 0.0f))
				cam_props.zNear = Max(cam_props.zNear, 1e-3f);
			EditorUI::DragFloat("Far", &cam_props.zFar, clipping_plane_prop_speed, 2000);
			EditorUI::SliderFloat("Move Speed", &cam_props.moveSpeed, 0.1f, 100.0f);
			EditorUI::SliderFloat("Rot Sensitivity", &cam_props.rotSensitivity, 0.01f, 0.1f);

			ImGui::Separator();

			ImGui::SliderFloat("Clipping Planes Near/Far edit speed WIP WIP", &clipping_plane_prop_speed, 0.0f, 5.0f);

			ImGui::PopID();
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("Rendering", EditorUI::kTreeNodeFlags))
		{
			auto Render_Inst_Ops = [](RenderInstanceFlags& flags)
				{
					ImGui::CheckboxFlags("Cast Shadow", (vx::uint32*)&flags, vx::uint32(RenderInstanceFlags::CastShadow));
					ImGui::CheckboxFlags("Receive Shadow", (vx::uint32*)&flags, vx::uint32(RenderInstanceFlags::ReceiveShadow));
					ImGui::CheckboxFlags("Use Texture", (vx::uint32*)&flags, vx::uint32(RenderInstanceFlags::UseTexture));
					ImGui::CheckboxFlags("Wireframe", (vx::uint32*)&flags, vx::uint32(RenderInstanceFlags::Wireframe));
				};

			RenderInstanceFlags* render_inst_flags[4] =
			{
				&mPhysicsRenderSettings.sphereInstanceFlags,
				&mPhysicsRenderSettings.boxInstanceFlags,
				&mPhysicsRenderSettings.capsuleInstanceFlags,
				&mPhysicsRenderSettings.planeInstanceFlags,
			};
			static constexpr const char* render_inst_names[4] =
			{
				"Sphere Render Options",
				"Box Render Options",
				"Capsule Render Options",
				"Plane Render Options",
			};
			for (int i = 0; i < 4; ++i)
			{
				//const char* name = render_inst_names[i];
				ImGui::PushID(&render_inst_names[i]);
				if (ImGui::TreeNodeEx(render_inst_names[i], EditorUI::kTreeNodeFlags))
				{
					Render_Inst_Ops(*render_inst_flags[i]);
					ImGui::TreePop();
				}
				ImGui::PopID();
			}

			{
				EditorUI::ScopePushItemWidth width(EditorUI::kSliderWidth);
				EditorUI::Combo("Physics Text Alignment", mPhysicsRenderSettings.textAlignment, kTextAlignmentModelNames);
			}
			EditorUI::SliderFloat("Physics Text Scale", &mPhysicsRenderSettings.textScale, 0.0001f, 0.1f, "%.5f");
			ImGui::Checkbox("Physics Use Dynamic Scale", &mPhysicsRenderSettings.useTestDynamicScale);
			float debug_gizmos_width = mDebugGizmos->GetLineWidth();
			if (EditorUI::SliderFloat("Debug Gizmos Width", &debug_gizmos_width, 0.01f, 4.0f))
				mDebugGizmos->SetLineWidth(debug_gizmos_width);
			ImGui::Checkbox("Draw World Axes at Origin", &mPhysicsRenderSettings.drawWorldAxes);
			EditorUI::DragFloat("World Axes Length", &mPhysicsRenderSettings.worldAxesLength, 0.01f, 150.0f);
			ImGui::TreePop();
		}

		//ImGui::Spacing();
		if (ImGui::TreeNodeEx("Lighting", EditorUI::kTreeNodeFlags))
		{
			ImGui::Text("Directional Lighting");
			DrawUI_LightingPanel();
			ImGui::TreePop();
		}
		if (ImGui::TreeNodeEx("Shadow", EditorUI::kTreeNodeFlags))
		{
			auto* p_shadow_data = mRenderer.ShadowDataPtr();
			EditorUI::DragFloat("View Near offset", &p_shadow_data->zNearOffset, 0.005f);
			EditorUI::DragFloat("View Offset", &p_shadow_data->distance, 0.05f);
			EditorUI::SliderFloat("View frustum split depth", &p_shadow_data->split_depth, 0.01f, 1.0f);
			if (!p_shadow_data->HasOriginQuery())
				ImGui::DragFloat3("View Origin", &p_shadow_data->origin[0], 0.1f);
			else
				ImGui::TextColored(ImVec4(0.1f, 0.8f, 0.2f, 1.0f), "Dynamic Origin, try modifing offset instead");
			ImGui::TreePop();
		}

		if (ImGui::TreeNodeEx("Scenarios Inspection", EditorUI::kTreeNodeFlags))
		{
			ScenariosInspectionPanel_Details();
			ImGui::TreePop();
		}
	}
	ImGui::End();

}

void Application::DrawProfilePanel()
{
#if !defined(VX_ENABLE_PROFILING)
	EditorUI::TextColoured(vx::Colour::sRed, "define -VX_ENABLE_PROFILING");
#else
	using namespace vx::Profiler;

#if !defined(TRACY_ENABLE) || !VX_USE_TRACY
	constexpr int MAX_SAMPLES = 200;
	static std::unordered_map<std::string_view, std::vector<float>> profile_samples;
	static int frame_index = 0;
	static char filter[128] = "";

	//auto& profiles = ProfilerCollector::Instance().CopyProfiles();
	//auto& profiles = ProfilerCollector::Instance().SnapshotProfiles();
	auto profiles = ProfilerCollector::Instance().SnapshotProfiles();


	auto Filter_Pass = [&](const std::string_view name, const char* filter)
		{
			if (!filter || filter[0] == '\0')
				return true;

			std::string f(filter);
			std::transform(f.begin(), f.end(), f.begin(), 
				[](unsigned char c) {
					return static_cast<char>(std::tolower(c));
				});

			std::stringstream ss(f);
			std::string or_chunk;

			while (std::getline(ss, or_chunk, '|'))
			{
				or_chunk.erase(0, or_chunk.find_first_not_of(" \t"));
				or_chunk.erase(or_chunk.find_last_not_of(" \t") + 1);

				if (or_chunk.empty())
					continue;

				std::stringstream and_split(or_chunk);
				std::string token;
				bool all_match = true;

				while (and_split >> token)
				{
					//if(name.empty())


					std::string hay(name);
					std::string needle = token;
					//std::transform(hay.begin(), hay.end(), hay.begin(), ::towlower);
					//std::transform(needle.begin(), needle.end(), needle.begin(), ::towlower);

					std::transform(hay.begin(), hay.end(), hay.begin(),
						[](unsigned char c) {
							return static_cast<char>(std::tolower(c));
						});
					std::transform(needle.begin(), needle.end(), needle.begin(),
						[](unsigned char c) {
							return static_cast<char>(std::tolower(c));
						});

					if (hay.find(needle) == std::string::npos)
					{
						all_match = false;
						break;
					}

					//if (hay.find(needle) != std::string::npos)
					//	return true;
				}

				if (all_match)
					return true;
			}

			return false;
			//while (ss >> or_chunk)
			//	if (name.find(or_chunk) == std::string_view::npos)
			//		return false;
			//return true;
			////return std::strlen(filter) > 0 && name.find(filter) == std::string_view::npos;
		};
#endif //!defined(TRACY_ENABLE) && VX_USE_TRACY


	ImGui::BeginTabBar("#Profiler --OLD NEED REWRITE");

	if (ImGui::BeginTabItem("App Profile -WIP"))
	{ 
#if defined(TRACY_ENABLE) && VX_USE_TRACY
		EditorUI::TextColoured(vx::Colour::sRed, "Check Tracy Profile, TRACY_ENABLE defined and VX_USE_TRACY");
#else
		///TO-DO: need to fix duplicate
		if (ImGui::InputText("Filter", filter, 128))
		{
			for (auto& [profile, samples] : profile_samples)
				if (!Filter_Pass(profile, filter))
					std::fill(samples.begin(), samples.end(), 0.0f);
		}
		ImGui::SetItemTooltip("Filter supports OR '|' and AND ' '.");
		ImGui::SameLine();
		if (ImGui::Button("Reset Profiles"))
		{
			auto& profile_inst = Profiler::ProfilerCollector::Instance();
			profile_inst.ResetProfiles();
			
			profiles.clear();
			profile_samples.clear();
			//return;
		}

		// Ensure sample buffers exist and update them from profiles
		for (const auto& [data, name] : profiles)
		{
			if (!Filter_Pass(name, filter))
				continue;

			auto it = profile_samples.find(name);
			if (it == profile_samples.end())
			{
				std::vector<float> buf(MAX_SAMPLES, 0.0f);
				auto res = profile_samples.emplace(name, std::move(buf));
				it = res.first;
			}
			// write latest sample into buffer at current index
			it->second[frame_index % MAX_SAMPLES] = static_cast<float>(data.lastMs);
		}

		static float padding = 0.0f;//12.0f;
		static float right_label_padding = 450.0f; // space for labels on right
		static float top_header_offset = 0.0f;//6.0f;
		// Draw Y-axis ticks/labels
		static int num_ticks = 2; //3; // 0%, 25%, 50%, 75%, 100%
		static bool avoid_label_colliding = false;
		static float sample_max_range_min = 0.1f;
		static float sample_max_range_max = 0.5f;
		// Header / small stats table
		//if (ImGui::TreeNodeEx("Profile Graph", EditorUI::kTreeNodeFlags | ImGuiTreeNodeFlags_DefaultOpen))
		//{
			// Reserve area and padding
			ImVec2 avail = ImGui::GetContentRegionAvail();
			const float top_header = ImGui::GetTextLineHeight() + top_header_offset;

			// Build graph rect (leave space for right labels)
			ImVec2 p = ImGui::GetCursorScreenPos();
			p.x += 40.0f;
			ImVec2 graph_pos = ImVec2(p.x + padding, p.y + padding + top_header);
			ImVec2 graph_size = ImVec2(
				std::max(64.0f, avail.x - padding * 2.0f - right_label_padding),
				std::max(80.0f, avail.y - padding * 2.0f - top_header)
			);

			ImDrawList* drawList = ImGui::GetWindowDrawList();

			// Background + border
			ImU32 bg = IM_COL32(22, 22, 22, 230);
			ImU32 border = IM_COL32(80, 80, 80, 200);
			drawList->AddRectFilled(graph_pos, ImVec2(graph_pos.x + graph_size.x, graph_pos.y + graph_size.y), bg);
			drawList->AddRect(graph_pos, ImVec2(graph_pos.x + graph_size.x, graph_pos.y + graph_size.y), border);


			// Compute a simple max for auto-scaling
			static float smooth_max_ms = 1.0f;
			float instant_max = 0.00001f;
			for (auto& kv : profile_samples)
				for (float v : kv.second)
					instant_max = std::max(instant_max, v);


			float rise_rate = 0.2f;
			float fall_rate = 0.05f;
			if (instant_max > smooth_max_ms)
				smooth_max_ms = smooth_max_ms * (1.0f - rise_rate) + instant_max * rise_rate;
			else
				smooth_max_ms = smooth_max_ms * (1.0f - fall_rate) + instant_max * fall_rate;

			float max_sample = smooth_max_ms;

			// give a little headroom
			float scale_y = (max_sample > 0.0f) ? (graph_size.y / (max_sample * 1.2f)) : (graph_size.y / 1.0f);
			scale_y = std::max(scale_y, 50.0f); // ensure visible scaling: pixels per ms

			auto _ceil = [](float v)
				{
					float mag = vx::Pow(10.0f, std::floor(std::log10(v))); ///1, 10, 100
					float n = v / mag;
					float step = (n < 1.0f) ? 1.0f : (n <= 2.0f) ? 2.0f
						: (n <= 5.0f) ? 5.0f : 10.0f;
					return step * mag;
				};
			float display_max = _ceil(max_sample * 1.1f);
			scale_y = graph_size.y / display_max;


			// Draw each profile line. Use deterministic color per name (hash).
			std::vector<float> used_label_ys;
			used_label_ys.reserve(profile_samples.size());

			for (auto& [name, samples] : profile_samples)
			{
				if (!Filter_Pass(name, filter))
					continue;

				// Stable color via hash -> HSV
				size_t h = std::hash<std::string_view>{}(name);
				float hue = (h & 0xFFFF) / float(0xFFFF);
				ImU32 col = ImColor::HSV(hue, 0.7f, 0.9f);

				// Draw polyline
				for (int i = 1; i < MAX_SAMPLES; ++i)
				{
					int si0 = (frame_index + i - 1) % MAX_SAMPLES;
					int si1 = (frame_index + i) % MAX_SAMPLES;
					float v0 = samples[si0];
					float v1 = samples[si1];

					float x0 = graph_pos.x + (i - 1) / float(MAX_SAMPLES - 1) * graph_size.x;
					float x1 = graph_pos.x + (i) / float(MAX_SAMPLES - 1) * graph_size.x;
					float y0 = graph_pos.y + graph_size.y - (v0 * scale_y);
					float y1 = graph_pos.y + graph_size.y - (v1 * scale_y);

					// clamp inside graph rect
					y0 = vx::Clamp(y0, graph_pos.y, graph_pos.y + graph_size.y);
					y1 = vx::Clamp(y1, graph_pos.y, graph_pos.y + graph_size.y);

					drawList->AddLine(ImVec2(x0, y0), ImVec2(x1, y1), col, 1.5f);
				}

				// Last sample marker + label
				int last_idx = (frame_index + MAX_SAMPLES - 1) % MAX_SAMPLES;
				float last_v = samples[last_idx];
				float label_y = graph_pos.y + graph_size.y - (last_v * scale_y);
				label_y = vx::Clamp(label_y, graph_pos.y, graph_pos.y + graph_size.y);

				// simple collision-avoid for labels (push up if too close)
				if (avoid_label_colliding)
				{
					for (float y : used_label_ys)
					{
						if (fabsf(y - label_y) < 12.0f)
							label_y -= 12.0f;
					}
				}
				used_label_ys.push_back(label_y);

				// dot and text on right
				ImVec2 dot_pos(graph_pos.x + graph_size.x, label_y);
				drawList->AddCircleFilled(dot_pos, 3.0f, col);
				ImVec2 textPos(graph_pos.x + graph_size.x + 6.0f, label_y - ImGui::GetTextLineHeight() * 0.5f);
				drawList->AddText(textPos, col, std::string(name).c_str());

			}

			// Advance frame index (do this once per frame)
			frame_index = (frame_index + 1) % MAX_SAMPLES;

			// Reserve the ImGui item space so layout doesn't collapse
			ImGui::Dummy(ImVec2(graph_size.x + right_label_padding + padding * 2.0f, graph_size.y + padding * 2.0f + top_header));
			// Draw Y-axis ticks/labels & grid 
			//static int numTicks = 5; // 0%, 25%, 50%, 75%, 100%
			for (int i = 0; i <= num_ticks; ++i)
			{
				float t = float(i) / float(num_ticks);
				float y = graph_pos.y + graph_size.y - t * graph_size.y; // invert y for ImGui coords
				drawList->AddLine(
					ImVec2(graph_pos.x - 4, y),
					ImVec2(graph_pos.x, y),
					IM_COL32(180, 180, 180, 255)
				);

				float msVal = t * max_sample * 1.2f; // 1.2 headroom
				char buf[16];
				snprintf(buf, sizeof(buf), "%.2fms", msVal);
				drawList->AddText(ImVec2(graph_pos.x - 50, y - ImGui::GetTextLineHeight() * 0.5f), IM_COL32(200, 200, 200, 255), buf);

				////grid 

				//drawList->AddLine(
				//	ImVec2(graph_pos.x, graph_pos.y + t * graphSize.y),
				//	ImVec2(graph_pos.x + graphSize.x, graph_pos.y + t * graphSize.y),
				//	IM_COL32(60, 60, 60, 120));

				drawList->AddLine(
					ImVec2(graph_pos.x, y),
					ImVec2(graph_pos.x + graph_size.x, y),
					IM_COL32(60, 60, 60, 120));
			}
	/*		ImGui::TreePop();
		}*/

		if (ImGui::TreeNodeEx("Settings", EditorUI::kTreeNodeFlags))
		{
			ImGui::DragFloat("Padding", &padding, 0.1f, 0.0f, 5.0f);
			ImGui::DragFloat("Right Label Padding", &right_label_padding, 1.0f, 140.0f, 500.0f);
			ImGui::DragFloat("Top Header Offset", &top_header_offset, 0.1f, 0.0f, 15.0f);
			ImGui::SliderInt("Tick", &num_ticks, 1, 6);
			ImGui::Checkbox("Avoid Label Colliding", &avoid_label_colliding);
			ImGui::SliderFloat("Sample Max Range Min", &sample_max_range_min, 0.01f, 0.2f);
			ImGui::SliderFloat("Sample Max Range Min", &sample_max_range_max, 0.1f, 2.0f);
			ImGui::TreePop();
		}

#endif ///defined(TRACY_ENABLE) && VX_USE_TRACY


		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Profile Timers --OLD"))
	{
#if defined(TRACY_ENABLE) && VX_USE_TRACY
		EditorUI::TextColoured(vx::Colour::sRed, "Check Tracy Profile, TRACY_ENABLE defined and VX_USE_TRACY");
#else
		///TO-DO: need to fix duplicate
		//static char filter[128] = "";
		if (ImGui::InputText("Filter", filter, 128))
		{
			for (auto& [profile, samples] : profile_samples)
				if (!Filter_Pass(profile, filter))
					std::fill(samples.begin(), samples.end(), 0.0f);
		}
		ImGui::SetItemTooltip("Filter supports OR '|' and AND ' '.");
		ImGui::SameLine();
		if (ImGui::Button("Reset Profiles"))
		{
			auto& profile_inst = Profiler::ProfilerCollector::Instance();
			profile_inst.ResetProfiles();
			profile_samples.clear();
			return;
		}
		//bool profile_timer_open = ImGui::TreeNodeEx("Profile Timers", EditorUI::kTreeNodeFlags | ImGuiTreeNodeFlags_DefaultOpen);

		// Ensure sample buffers exist and update them from profiles
		for (const auto& [data, name] : profiles)
		{
			if (!Filter_Pass(name, filter))
				continue;


			//if (profile_timer_open)
			//{
			ImVec4 col = data.avgMs < 0.1 ? ImVec4(0, 1, 0, 1)
					: data.avgMs < 0.5 ? ImVec4(1, 1, 0, 1)
					: ImVec4(1, 0, 0, 1);


			ImGui::TextColored(col, "%-40s last: %.4f avg: %.4f max: %.4f (samples: %llu)",
					name.data(), data.lastMs,
					data.avgMs, data.maxMs, (unsigned long long)(data.samples));
			//}
		}

		//if (profile_timer_open)
		//	ImGui::TreePop();
#endif ///defined(TRACY_ENABLE) && VX_USE_TRACY
		ImGui::EndTabItem();
	}

	if (ImGui::BeginTabItem("Physics Stat --OLD"))
	{
		if (!mPhysicsWorld)
			EditorUI::TextColoured(vx::Colour::sRed, "Physics World does not exist");
		else
		{
			ImGui::Text("Bodies count: %u", static_cast<uint>(mPhysicsWorld->Bodies().size()));
			vx::BVHBroadphase<AABB>* broad_phase;// = mPhysicsWorld->GetBVH_AABB_Broadphase();
			{
				auto* _v = mPhysicsWorld->GetBroadphase();
				if (_v->Type() != vx::BroadphaseType::BVH)
					return;
				broad_phase = static_cast<vx::BVHBroadphase<AABB>*>(_v);
			}
			if (broad_phase)
			{
				auto stat = broad_phase->GetTreeStat().stats;
				ImGui::Text("%s", stat->AsString().Data());
				float balance_due_depth = broad_phase->GetTreeStat().tree->ComputeDepthImbalance();
				ImGui::TextColored(((balance_due_depth < 0.5) ? ImVec4(0.0, 1.0, 0.0, 1.0) :
					((balance_due_depth > 0.8) ? ImVec4(1.0, 0.0, 0.0, 1.0) :
						ImVec4(1.0, 1.0, 0.0, 1.0))), "Imbalance due aver depth %f", balance_due_depth);
				ImGui::Text("Average transversal Jump %f", broad_phase->GetTreeStat().tree->ComputeAverageJump());
			}
		}

		ImGui::EndTabItem();
	}


	if (ImGui::BeginTabItem("Memory Usage --OLD"))
	{
#if PROFILE_MEM_ALLOC
		size_t _bytes = vx::sMemoryProfile.CurrentAllocBytes();
		ImGui::Text("Current Allocate Count: %llu.", vx::sMemoryProfile.CurrentAllocCount());
		if (vx::ToKilobyte(_bytes) < 1e+3)
			ImGui::Text("Current Allocate Bytes: %llu Bytes [%.2f kB | %.2f KiB].",
				_bytes, vx::ToKilobyte(_bytes), vx::ToKibibyte(_bytes));
		else
			ImGui::Text("Current Allocate Bytes: %llu Bytes [%.2f MB | %.2f MiB].",
				_bytes, vx::ToMegabyte(_bytes), vx::ToMegabyte(_bytes));

		_bytes = vx::sMemoryProfile.allocatedBytes;
		ImGui::Text("\nTotal Allocated Calls: %llu.", vx::sMemoryProfile.allocs);
		if (vx::ToKilobyte(_bytes) < 1e+3)
			ImGui::Text("Total Allocate Bytes: %llu Bytes [%.2f kB | %.2f KiB].",
				_bytes, vx::ToKilobyte(_bytes), vx::ToKibibyte(_bytes));
		else
			ImGui::Text("Total Allocate Bytes: %llu Bytes [%.2f MB | %.2f MiB].",
				_bytes, vx::ToMegabyte(_bytes), vx::ToMegabyte(_bytes));


		_bytes = vx::sMemoryProfile.deallocatedBytes;
		ImGui::Text("\nTotal Deallocated calles: %llu .", vx::sMemoryProfile.deallocs);
		if (vx::ToKilobyte(_bytes) < 1e+3)
			ImGui::Text("Total Deallocated Bytes: %llu Bytes [%.2f kB | %.2f KiB].",
				_bytes, vx::ToKilobyte(_bytes), vx::ToKibibyte(_bytes));
		else
			ImGui::Text("Total Deallocated Bytes: %llu Bytes [%.2f MB | %.2f MiB].",
				_bytes, vx::ToMegabyte(_bytes), vx::ToMegabyte(_bytes));
#else
		EditorUI::TextColoured(vx::Colour::sRed, "Enable PROFILE_MEM_ALLOC flag");
#endif // PROFILE_MEM_ALLOC
		ImGui::EndTabItem();
	}

	ImGui::EndTabBar();
#endif // VPHX_ENABLE_PROFILING
}

void Application::CreateNewCustomPhysicsObject()
{
	if (ImGui::Begin("CreateNewCustomPhysicsObject", &mPhysicsUIPanels.createNewCustomPhysicsObject))
	{
		auto bind_texture_sampler = [](const ImDrawList* /*parent_list*/, const ImDrawCmd* cmd)
			{
				struct SamplerHandle
				{
					uint32_t sampler;
				};

				SamplerHandle* handle = (SamplerHandle*)cmd->UserCallbackData;
				if (!handle)return;
				glBindSampler(0, handle->sampler);
			};

			struct SamplerHandle
			{
				uint32_t sampler;
			};

			static SamplerHandle handle{ mRenderer.GetASampler()->ID() };

			ImDrawList* dl = ImGui::GetWindowDrawList();
			dl->AddCallback(bind_texture_sampler, &handle);

			static ImVec2 preview_img_size = ImVec2(100, 100);

			auto draw_object_item = [](const Texture* tex, bool clickable = true, ImVec2* custom_size = nullptr)
			{
				ImVec2 _img_size = (custom_size) ? *custom_size : preview_img_size;
				//_img_size.y *= static_cast<float>(tex->Height()) / static_cast<float>(tex->Width());
				_img_size.x *= static_cast<float>(tex->Width()) / static_cast<float>(tex->Height());


				///capute position 
				ImVec2 img_left_pos = ImGui::GetCursorPos();
				ImGui::Image((ImTextureID)(intptr_t)tex->ID(), _img_size,
					ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));


				bool selected = false;
				if (clickable && ImGui::IsItemHovered())
				{
					ImVec2 _img_min = ImGui::GetItemRectMin();
					ImVec2 _img_max = ImGui::GetItemRectMax();

					//ImGui::InvisibleButton("##euler_editor", drag_panel_size);

					ImGui::SetCursorPos(img_left_pos);


					if (ImGui::Selectable("##editor", true, ImGuiSelectableFlags_AllowDoubleClick, preview_img_size))
						selected = true;

					//ImGui::Button("euler_editor", preview_img_size);

		
					
					//ImGui::SameLine();

					ImDrawList* draw_list = ImGui::GetWindowDrawList();
					vx::Colour col = vx::Colour(0.0f, 0.0f, 1.0f, 1.0f);
					draw_list->AddRect(_img_min, _img_max, col);
				}

				ImGui::SameLine();
				ImGui::Text("%s", tex->DebugName().data());

				return selected;
			};
		

			////const Texture* tex = mRenderer.mCheckersTexture.get();
			//draw_object_item(mRenderer.mCheckersTexture.get());
			//ImGui::Separator();
			//draw_object_item(mRenderer.mBrickTexture.get());
			//ImGui::Separator();

			//for(const auto& obj : mCustomPhysicsObjs)
			//{
			//	draw_object_item(obj.previewTexture.get());
			//	ImGui::Separator();
			//}



			if (ImGui::BeginTable("table_nested1", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable | ImGuiTableFlags_Hideable))
			{
				//ImGui::TableSetupColumn("A0");
				//ImGui::TableSetupColumn("A1");
				//ImGui::TableHeadersRow();

			
				static vx::uint32 selected_item_idx = vx::uint32(-1);
				ImGui::TableNextColumn();
				if (ImGui::BeginTable("table_nested2", 1, ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable | ImGuiTableFlags_Hideable))
				{
					uint32 idx = 0;
					for (const auto& obj : mCustomPhysicsObjs)
					{
						ImGui::TableNextRow();
						ImGui::TableNextColumn();
						//draw_object_item(obj.previewTexture.get());
						selected_item_idx = (draw_object_item(obj.previewTexture.get())) ? idx : selected_item_idx;
						idx++;
					}

					ImGui::EndTable();
				}

				/// infor
				ImGui::TableNextColumn(); 
				ImGui::Text("Inspector");

				if (selected_item_idx != uint32(-1))
				{
					ImVec2 img_size = ImVec2(50, 50);

					CustomPhysicsObject obj = mCustomPhysicsObjs[selected_item_idx];
					draw_object_item(obj.previewTexture.get(), false, &img_size);
					
					static bool spawn_cam_pos = false;
					switch (obj.mObjectType)
					{
					case ScenarioObjectType::Ragdoll:
					{
						static vx::RagdollSettings ragdoll_settings;

						ImGui::Text("Ragdoll Settings");
						ImGui::DragFloat3("Position", &ragdoll_settings.position[0]);
						EditorUI::HelpInformation("Spawn from view with offset; uses camera position with forward and create new physics body offset from view value");
						if (ImGui::Checkbox("Spawn from view with offset", &spawn_cam_pos))
							ragdoll_settings.position = vx::Vec3::Zero();

						if (spawn_cam_pos)
							ragdoll_settings.position = (mCamera.Position() + (mCamera.Forward() * mNewPhyObjectSettings.offsetFromView));

						ImGui::SliderFloat("limbs offset", &ragdoll_settings.limbsOffset, 0.0f, 2.0f);
						ImGui::Checkbox("Split Torso", &ragdoll_settings.splitTorso);

						if (ragdoll_settings.mShapesType != vx::ShapeType::Box)
						{
							ImGui::SameLine();
							ImGui::TextColored(ImVec4(1, 1, 0, 1), "Only support Box split torso");
						}

						constexpr const char* sp_type_names[] = { "Box", "Capsule" };
						int curr_sp_type = (ragdoll_settings.mShapesType != vx::ShapeType::Capsule) ? 0 : 1;
						if (ImGui::Combo("Shape Type", &curr_sp_type, sp_type_names, IM_ARRAYSIZE(sp_type_names)))
							ragdoll_settings.mShapesType = (curr_sp_type == 0) ? vx::ShapeType::Box : vx::ShapeType::Capsule;

						if (!mPhysicsWorld)
							ImGui::TextColored(ImVec4(1, 0, 0, 1), "No Physics World");

						if (ImGui::Button("Spawn"))
						{
							/// hack to prevent defaulting to split box torso
							if (ragdoll_settings.mShapesType == ShapeType::Capsule && ragdoll_settings.splitTorso)
							{
								vx::RagdollSettings settings = ragdoll_settings;
								settings.splitTorso = false;
								mCurrScenario->CreateRagdoll(settings, nullptr);
							}
							else
								mCurrScenario->CreateRagdoll(ragdoll_settings, nullptr);
						}
						break;
					}
					case ScenarioObjectType::Jenga:
					{
						static Scenario::ScenarioJengaSetting jenga_settings;

						ImGui::Text("Jenga Settings");
						ImGui::DragFloat3("Position", &jenga_settings.basePosition[0]);
						//static bool spawn_cam_pos = false;
						EditorUI::HelpInformation("Spawn from view with offset; uses camera position with forward and create new physics body offset from view value");
						if (ImGui::Checkbox("Spawn from view with offset", &spawn_cam_pos))
							jenga_settings.basePosition = vx::Vec3::Zero();

						if (spawn_cam_pos)
							jenga_settings.basePosition = (mCamera.Position() + (mCamera.Forward() * mNewPhyObjectSettings.offsetFromView));


						ImGui::Checkbox("Dyanmic bodies", &jenga_settings.dynamicBodies);
						ImGui::SliderFloat("Bodies friction", &jenga_settings.bodiesFriction, 0.0f, 1.0f);
						ImGui::SliderFloat("Bodies restitution", &jenga_settings.bodiesRestitution, 0.0f, 1.0f);

						ImGui::DragFloat3("Shape half extent", &jenga_settings.half_extent[0]);
						ImGui::DragInt("layer count", &jenga_settings.layers);
						ImGui::DragFloat("gap", &jenga_settings.gap);

						if (!mPhysicsWorld)
							ImGui::TextColored(ImVec4(1, 0, 0, 1), "No Physics World");

						if (ImGui::Button("Spawn"))
							mCurrScenario->CreateJenga(jenga_settings);

						break;
					}
					default:
						//ImGui::TextColored(ImVec4(1, 1, 0, 1), "UNKNOWN object type");
						//VX_ASSERT_WARN("UNKNOWN object type");


						//static Scenario::StructureConfig structure_config = {
						//		vx::Vec3(1, 10, 10),
						//		vx::Vec3(0.5f),
						//		vx::Vec3(0.0f, 0.5f, 0.0f),
						//	structure_config.GetSize = [&](int layer)
						//		{
						//			//vx::Vec3& c = structure_config.count;
						//			//return vx::Vec2(c.X(), c.Z()) - vx::Vec2(0.0f, layer);

						//			const vx::Vec3& c = structure_config.count;
						//			float step = float(layer) * 0.5f;
						//			return vx::Vec2(c.X(), c.Z()) - vx::Vec2(step, step);
						//		}
						//};

						static Scenario::StructureConfig structure_config = {
								vx::Vec3(1, 10, 10), vx::Vec3(0.5f), vx::Vec3(0.0f, 0.5f, 0.0f),
								[&](int layer){
								const vx::Vec3& c = structure_config.count;
								float step = float(layer) * 0.5f;
								return vx::Vec2(c.X(), c.Z()) - vx::Vec2(step, step);},
							nullptr, nullptr
						};
						//structure_config.count = vx::Vec3(1, 10, 10);
						static bool first_call = true;
						bool updated = (first_call) || false;

						static int counts[] = { 1, 10, 10 };

						enum class Type : vx::uint8 {
							Pyramid1D,
							Wall,
							Ziggurat,
							Ramp
						};

						static Type structure_type = Type::Pyramid1D;

						constexpr const char* structure_type_names[] = { "Pyramid1D", "Wall", "Ziggurat", "Ramp"};
						int curr_structure_type = int(structure_type);
						if (ImGui::Combo("Shape Type", &curr_structure_type, structure_type_names, IM_ARRAYSIZE(structure_type_names)))
						{
							structure_type = Type(curr_structure_type);
							updated = true;
						}

						updated |= ImGui::DragInt3("Count", &counts[0]);
						updated |= ImGui::DragFloat3("Half extent", &structure_config.halfExtent[0], 0.1f);
						updated |= ImGui::DragFloat3("Position", &structure_config.basePos[0], 0.1f);
						updated |= ImGui::DragFloat3("Euler", &mSampleStructure.euler[0], 0.25f);

						ImGui::Separator();

						static bool dynamic = true;
						static float bodies_friction = 0.8f;
						static float bodies_restitution = 0.05f;
						ImGui::Checkbox("Dyanmic bodies", &dynamic);
						ImGui::SliderFloat("Bodies friction", &bodies_friction, 0.0f, 1.0f);
						ImGui::SliderFloat("Bodies restitution", &bodies_restitution, 0.0f, 1.0f);

						ImGui::Spacing();
						ImGui::Text("Bodies Count: %u", (uint32)mSampleStructure.positions.size());
						ImGui::Spacing();

						switch (structure_type)
						{
						case Type::Pyramid1D:
						{
							structure_config.GetSize = [&](int layer)
								{
									vx::Vec3& c = structure_config.count;
									return vx::Vec2(c.X(), c.Z()) - vx::Vec2(0.0f, float(layer));
								};
							structure_config.GetOffset = {};
							break;
						}
						case Type::Wall:
						{
							structure_config.GetSize = {};
							structure_config.GetOffset = {};
							break;
						}
						case Type::Ziggurat:
						{
							structure_config.GetSize = [&](int layer)
								{
									const vx::Vec3& c = structure_config.count;
									float step = float(layer) * 0.5f;
									return vx::Vec2(c.X(), c.Z()) - vx::Vec2(step, step);
								};
							structure_config.GetOffset = {};
							break;
						}
						case Type::Ramp:
						{
							structure_config.GetSize = [&](int layer)
								{
									vx::Vec3& c = structure_config.count;
									return vx::Vec2(c.X(), c.Z()) - vx::Vec2(float(layer), 0);
								};
							structure_config.GetOffset = [&](int layer)
								{
									return vx::Vec3(float(layer) * 0.5f, 0, 0);
								};
						}
							break;
						default:
							VX_ASSERT(false);
							break;
						}


						first_call = false;



						if(updated)
						{
							structure_config.count = vx::Vec3(float(counts[0]), float(counts[1]), float(counts[2]));
							mSampleStructure.positions.clear();
							mSampleStructure.halfExtent = structure_config.halfExtent;
							vx::Vec3 angle_rad = vx::DegToRad(vx::Vec3::LoadFloat3Raw(mSampleStructure.euler));
							mCurrScenario->SampleStructure(mSampleStructure.positions, vx::Quat::FromEulerAngle(angle_rad), structure_config);
						}

						if (ImGui::Button("Create Structure"))
						{
							vx::BodySettings body_setting = (dynamic) ? vx::BodySettings::DefaultDynamicConstruct() : vx::BodySettings::DefaultStaticConstruct();
							body_setting.friction = bodies_friction;
							body_setting.restitution = bodies_restitution;
							body_setting.shape = vx::MakeRef<vx::BoxShape>(structure_config.halfExtent);
							vx::Vec3 angle_rad = vx::DegToRad(vx::Vec3::LoadFloat3Raw(mSampleStructure.euler));
							mCurrScenario->CreateStructure(body_setting, structure_config, vx::Quat::FromEulerAngle(angle_rad));
						}
						break;
					}


				}

				ImGui::EndTable();
			}

	}
	ImGui::End();
}



void Application::DrawUI_LightingPanel()
{
	vx::Vec3& light_dir = mRenderer.GetDirectionalLightDir();
	ImGui::DragFloat3("light direction", &light_dir[0], 0.1f, -1.0f, 1.0f);
	vx::Vec4 light_col = mRenderer.GetDirectionalLightColour();
	if (ImGui::ColorEdit3("light colour", &light_col[0]))
		mRenderer.SetDirectionalLightColour(vx::Colour(light_col));
	float _v = mRenderer.GetDirectionalLightIntensity();
	if (ImGui::SliderFloat("Light intesity", &_v, 0.0f, 1.0f))
		mRenderer.SetDirectionalLightIntensity(_v);

	//static vx::Quat light_rotation = vx::Quat::LookRotation(light_dir, vx::Vec3::Up());
	static vx::Vec3 angles = vx::RadToDeg(vx::Quat::LookRotation(light_dir, vx::Vec3::Up()).GetEulerAngles());
	
	if (ImGui::TreeNodeEx("Orientation", EditorUI::kTreeNodeFlags))
	{
		bool changed = EditorUI::DragFloat("Pitch", &angles[0], 1.0f);
		changed |= EditorUI::DragFloat("Yaw", &angles[1], 1.0f);
		ImGui::Text("Roll: %f", angles.Z());
		if (changed)
		{
			angles.SetZ(0.0f);
			angles[1] = fmod(angles[1] + 180.0f, 360.0f) - 180.0f;
			angles[0] = fmod(angles[0] + 180.0f, 360.0f) - 180.0f;
			vx::Quat q = vx::Quat::FromEulerAngle(vx::DegToRad(angles));
			//from world rotation
			light_dir = (q.InverseRotate(vx::Vec3::Forward())).Normalised();
		}
		static vx::Vec2 drag_pad_size = vx::Vec2(200.0f);
		if (ImGui::BeginChild("Euler", ImVec2(ImGui::GetWindowWidth(), drag_pad_size.Y() + 75.0f)))
		{
			bool b = true;
			if (EditorUI::EditEulerWithDrag(angles, b, drag_pad_size, mRenderer.GetmDirLightDebugRTPtr()->GetAttachment(0)->GetBuffer()))
			{
				//from world rotation
				vx::Quat q = vx::Quat::FromEulerAngle(vx::DegToRad(angles)).Normalised();
				light_dir = (q.InverseRotate(vx::Vec3::Forward())).Normalised();
			}
		}
		ImGui::EndChild();

		if (ImGui::TreeNodeEx("Light Editor Gizmos setting", EditorUI::kTreeNodeFlags))
		{
			mLightDebugProps.dirty |= ImGui::DragFloat3("view position", &mLightDebugProps.viewPosition[0], 0.1f);
			mLightDebugProps.dirty |= ImGui::DragFloat3("view target", &mLightDebugProps.viewTarget[0], 0.1f);
			mLightDebugProps.dirty |= EditorUI::SliderFloat("arrow width", &mLightDebugProps.arrowWidth, 0.0f, 1.0f);
			mLightDebugProps.dirty |= EditorUI::SliderFloat("arrow height", &mLightDebugProps.arrowHeight, 0.0f, 1.0f);
			ImGui::Checkbox("Enable Draw", &mLightDebugProps.enableDraw);
			ImGui::TreePop();
		}

		ImGui::TreePop();
	}

	if (ImGui::Button("Invert Light"))
	{
		light_dir = -light_dir;
		angles = vx::RadToDeg(vx::Quat::LookRotation(light_dir, vx::Vec3::Up()).GetEulerAngles());
	}
	ImGui::SameLine();
	if (ImGui::Button("Align to Camera"))
	{
		light_dir = mCamera.Forward().Normalised();
		angles = vx::RadToDeg(vx::Quat::LookRotation(light_dir, vx::Vec3::Up()).GetEulerAngles());
	}

}



vx::RefConst<vx::Shape> Application::TryGetCreatedShape(const vx::Float3& he, float density, const vx::ShapeType shape_type) const
{
	auto CompareProp = [](const vx::RefConst<vx::Shape>& shape, const vx::Float3& he, float p, const vx::ShapeType shape_type)
		{
			if (!shape) return false;

			vx::Float3 halfExtents;
			shape->HalfExtents().Store(halfExtents);
			float density = shape->Density();
			vx::ShapeType shapeType = shape->Type();


			return halfExtents == he &&
				density == p &&
				shapeType == shape_type;
		};

	for (const auto& c : mCreatedShape)
		if (CompareProp(c, he, density, shape_type))
			return c;
	return nullptr;
}

void Application::PhysicsInteraction()
{
	if (!mPhysicsWorld && !mParticleWorld) return;

	bool create_obj = Input::GetKeyDown(InputKeyCode::Space) || (mNewPhyObjectSettings.allowKeyHeld && Input::GetKey(InputKeyCode::Space));
	
	if (create_obj)
	{
		vx::Vec3 dir = (mNewPhyObjectSettings.spawnFromView) ? mCamera.Forward() : vx::Vec3::Zero();

		/// for convenie offset in the forward direction when spawning from view 
		const Vec3 position = (mNewPhyObjectSettings.spawnFromView) ? mCamera.Position() + dir * mNewPhyObjectSettings.offsetFromView : vx::Vec3::Zero();
		const Vec3 impluse = dir * ((mNewPhyObjectSettings.applyImpulseAndVel) ? mNewPhyObjectSettings.impulse : 0.0f);

		if (mPhysicsWorld != nullptr && mNewPhyObjectSettings.type == CreatePhysicsObjectSettings::Type::Body)
		{
			vx::BodySettings body_settings = (mNewPhyObjectSettings.isDynamic) ?
				vx::BodySettings::DefaultDynamicConstruct() : vx::BodySettings::DefaultStaticConstruct();
			body_settings.position = position;
			body_settings.density = mNewPhyObjectSettings.density;

			if(mNewPhyObjectSettings.overrideMasses)
			{
				body_settings.overrideMasses = mNewPhyObjectSettings.overrideMasses;
				body_settings.mass = mNewPhyObjectSettings.mass;
				if(mNewPhyObjectSettings.multiplyInertiaTensor_Mass)
				{
					Float3 v = mNewPhyObjectSettings.inertia;
					float m = mNewPhyObjectSettings.mass;
					body_settings.inertia = vx::Float3(v.x * m, v.y * m, v.z * m);
				}
				else
					body_settings.inertia = mNewPhyObjectSettings.inertia;
			}
			body_settings.impluse = impluse;
			body_settings.intialVelocity = (mNewPhyObjectSettings.applyImpulseAndVel) ? dir * mNewPhyObjectSettings.initialLinearVelocity : vx::Vec3::Zero();
			body_settings.linearDamping = mNewPhyObjectSettings.damping;
			body_settings.angularDamping = mNewPhyObjectSettings.angularDamping;
			body_settings.friction = mNewPhyObjectSettings.friction;
			body_settings.restitution = mNewPhyObjectSettings.restitution;

			
			//CacheData out_cache_data;
			vx::RefConst<Shape> shape = TryGetCreatedShape(mNewPhyObjectSettings.halfExtents,
				mNewPhyObjectSettings.density, mNewPhyObjectSettings.bodyShape);


			if (shape)
				body_settings.shape = shape;
			else
			{

				[[maybe_unused]] float density = 0.0f;
				if (body_settings.motionType == EMotionType::Dynamic)
					//for old deprecated
					if (body_settings.mass > 0.0f) //to support deprecated method
						density = body_settings.density;

				if (mNewPhyObjectSettings.bodyShape == vx::ShapeType::Box)
				{
					vx::BoxShapeSettings settings(vx::Vec3::LoadFloat3Raw(mNewPhyObjectSettings.halfExtents));

					//for old deprecated
					//if (body_settings.mass > 0.0f) //to support deprecated method
						settings.SetDensity(body_settings.density);
					body_settings.shape = vx::MakeRef<BoxShape>(settings);
				}
				else if (mNewPhyObjectSettings.bodyShape == vx::ShapeType::Capsule)
				{
					auto& he = mNewPhyObjectSettings.halfExtents;
					float actual_half_height = he.y * 0.5f;
					vx::CapsuleShapeSettings settings(he.x, actual_half_height);

						settings.SetDensity(body_settings.density);
					body_settings.shape = vx::MakeRef<CapsuleShape>(settings);
				}
				else
				{
					vx::SphereShapeSettings settings(mNewPhyObjectSettings.halfExtents.x);
					settings.SetDensity(body_settings.density);
					body_settings.shape = vx::MakeRef<SphereShape>(settings);
				}


				//cache shape prop
				mCreatedShape.push_back(body_settings.shape);
			}
			
			body_settings.debug_name = body_settings.shape->ShapeTypeName();

			for(size_t i = 0; i < size_t(mNewPhyObjectSettings.count); ++i)
				mPhysicsWorld->CreateBody(body_settings);

			if (mNewPhyObjectSettings.pauseOnShoot)
				mPhysicsAppSetting.StateStats().paused = true;
		}
		else if(mParticleWorld)
		{
			float mass = (mNewPhyObjectSettings.newAsAnchor) ? 0.0f : mNewPhyObjectSettings.mass;
			vx::Particles::Particle* p = mParticleWorld->CreateParticle(vx::Vec3::Zero(),
				mass, 1.0f, mNewPhyObjectSettings.damping);
			p->AddImpluse(impluse);

			if (mNewPhyObjectSettings.newAsAnchor)
				mLastAnchor = p;


			if (mNewPhyObjectSettings.attachWithLast && mParticleWorld->GetParticleCount() > 2)
			{
				auto& particles = mParticleWorld->GetParticles();

				auto last_particle = &particles[particles.size() - 2];
				mParticleWorld->CreateSpringConstraint(last_particle, p);
			}

		}
	}


	if (mPhysicsWorld && mDebugAngularImpulse.apply)
	{
		auto& bodies = mPhysicsWorld->Bodies();
		Vec3 pointA = vx::Vec3::LoadFloat3Raw(mDebugAngularImpulse.pointA);
		Vec3 impluse =vx::Vec3::LoadFloat3Raw(mDebugAngularImpulse.impluse);
		for (auto& body : bodies)
		{
			if(mDebugAngularImpulse.onlyAngularImpluse)
				body.ApplyAngularImpulse(impluse, pointA);
			else
				body.ApplyImpulse(impluse, pointA);
		}

		mDebugAngularImpulse.apply = false;
	}



	if (mExternalEffectDynamicBodyInfo.pending)
	{
		for(int i = 0; i < mExternalEffectDynamicBodyInfo.N; ++i)
		{
			vx::Body& body = mPhysicsWorld->GetBodyManager().GetBody(mExternalEffectDynamicBodyInfo.selectedBodies[i]);

			vx::Vec3 im = vx::Vec3::LoadFloat3Raw(mExternalEffectDynamicBodyInfo.impluse);
			vx::Vec3 f = vx::Vec3::LoadFloat3Raw(mExternalEffectDynamicBodyInfo.force);
			body.AddForce(f);
			body.ApplyImpulse(im);
		}
		mExternalEffectDynamicBodyInfo.Reset();
	}

}

void Application::DrawHelpWindow(bool& p_open)
{
	if(mUI.BeginPanel("Controls", &p_open, 400, 480, 
		EditorUI::PanelScreenAnchor::Center, 
		vx::Vec2(1.0f), ImGuiWindowFlags_NoCollapse))
	//if (ImGui::Begin("Help", &p_open))
	{
		ImGui::SeparatorText("Inputs & Shortcuts");
		if (ImGui::BeginTable("##HelpGrid", 2,
			ImGuiTableFlags_None | ImGuiTableFlags_SizingFixedFit))
		{
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("F1");
			ImGui::TableNextColumn();
			ImGui::Text("Toggle Help");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Tab");
			ImGui::TableNextColumn();
			ImGui::Text("Toggle UI");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("F11");
			ImGui::TableNextColumn();
			ImGui::Text("Toggle full screen");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Esc");
			ImGui::TableNextColumn();
			ImGui::Text("Exit full screen");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("WASD");
			ImGui::TableNextColumn();
			ImGui::Text("Camera navigation");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Q|E");
			ImGui::TableNextColumn();
			ImGui::Text("Camera up|down");

			ImGui::TableNextRow();
			ImGui::Spacing();
			ImGui::TableNextRow();
			ImGui::Spacing();

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Ctrl + N");
			ImGui::TableNextColumn();
			ImGui::Text("Open Create Body Panel");


			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Space");
			ImGui::TableNextColumn();
			ImGui::Text("Spawn body");


			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Ctrl + R");
			ImGui::TableNextColumn();
			ImGui::Text("Reset/Reload");


			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("P/Pause");
			ImGui::TableNextColumn();
			ImGui::Text("Pause/Resume");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("F10");
			ImGui::TableNextColumn();
			ImGui::Text("Single Step");


			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Left Shift + F10");
			ImGui::TableNextColumn();
			ImGui::Text("Multi N Step");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Ctrl + V");
			ImGui::TableNextColumn();
			ImGui::Text("Toggle V-Sync");

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::Text("Mouse Right click");
			ImGui::TableNextColumn();
			ImGui::Text("Toggle cursor lock");

			ImGui::EndTable();
		}
	}
	ImGui::End();
}

#include <functional>
void Application::DrawBVHNodesOverlay(bool& open)
{
	vx::BVHBroadphase<AABB>* broad_phase = nullptr;
	{
		auto* _v = mPhysicsWorld->GetBroadphase();
		if (_v->Type() != vx::BroadphaseType::BVH)
			return;
		broad_phase = static_cast<vx::BVHBroadphase<AABB>*>(_v);
	}
#pragma region NEW

	auto* root = (broad_phase->GetTreeStat()).tree->GetRoot();
	auto* tree = (broad_phase->GetTreeStat()).tree;
	if (!root) return;

	if (ImGui::Begin("BVH Tree structure -WIP", &open, ImGuiWindowFlags_NoBackground))
	{
		static float node_width = 20.0f;
		static float node_height = 10.0f;
		static float vertical_spacing = 45.5f;
		static float horizontal_spacing = 35.0f;
		static float root_offset_y = 0.5f;
		static int root_depth = 0;

		if (ImGui::TreeNode("Setting"))
		{
			EditorUI::DragFloat("node width", &node_width, 0.1f, 10.0f, 300.0f);
			EditorUI::DragFloat("node height", &node_height, 0.1f, 10.0f, 200.0f);
			EditorUI::DragFloat("vertical spacing", &vertical_spacing, 0.1f, 10.0f, 300.0f);
			EditorUI::DragFloat("horizontal_spacing", &horizontal_spacing, 0.1f, 10.0f, 300.0f);
			EditorUI::DragFloat("root offset y", &root_offset_y, 0.1f, 0.0f, 10.0f);
			ImGui::TreePop();
		}

		ImGui::Text("Tree Depth %d", root_depth);
		ImGui::BeginChild("BVHScroll", ImVec2(0, 0), true, ImGuiWindowFlags_HorizontalScrollbar | ImGuiWindowFlags_AlwaysVerticalScrollbar);


		std::function<int(const vx::BVHTree<AABB>::NodeID&)> tree_depth =
			[&](auto& id) -> int
			{
				if (id == vx::BVHTree<AABB>::kInvalidNode)return 0;
				const vx::BVHTree<AABB>::Node* n = tree->GetNode(id);
				if (n->IsLeaf()) return 1;
				return 1 + std::max(tree_depth(n->children[0]), tree_depth(n->children[1]));
			};

		std::function<int(const vx::BVHTree<AABB>::NodeID& id)> leaves_count =
			[&](auto& id) -> int
			{
				if (id == vx::BVHTree<AABB>::kInvalidNode)return 0;
				const vx::BVHTree<AABB>::Node* n = tree->GetNode(id);
				if (n->IsLeaf()) return 1;
				return leaves_count(n->children[0]) + leaves_count(n->children[1]);
			};


		std::unordered_map<int, int> level_counts;
		std::function<void(const vx::BVHTree<AABB>::Node*, int)> count_levels =
			[&](auto* n, int depth)
			{
				if (!n)return;
				level_counts[depth]++;
				if(n->IsInternal())
				{
					count_levels(tree->GetNode(n->children[0]), depth + 1);
					count_levels(tree->GetNode(n->children[1]), depth + 1);
				}
			};

			count_levels(root, 0);
		[[maybe_unused]] int max_width = std::max_element(level_counts.begin(), level_counts.end(),
			[](auto& a, auto& b) {
			return a.second < b.second;
		}) -> second;

		//{
			int depth = tree_depth(root->id);
			int leaves = leaves_count(root->id);
			root_depth = leaves;
			float content_width = leaves * (node_width + horizontal_spacing);
			float content_height = depth * (node_height + vertical_spacing);
			//ImGui::Button("test button", ImVec2(content_width, content_height));
			static float x_min = FLT_MAX;// (ImGui::GetWindowSize().x * 0.5f) - (content_width * 0.5f);
			static float y_min = FLT_MAX;// ImGui::GetCursorStartPos().y;
			//use last frame hack
			const ImVec2 local = ImVec2(x_min, y_min);
			//ImGui::SetCursorScreenPos(local);
			//ImGui::Dummy(ImVec2(content_width, content_height));

			ImGui::SetCursorPos(local);
			ImGui::Dummy(ImVec2(content_width, content_height));
			x_min = FLT_MAX;
			//y_min = FLT_MAX;
		//}

		ImDrawList* draw_list = ImGui::GetWindowDrawList();
		const ImVec2 win_pos = ImGui::GetWindowPos();
		const ImVec2 cursor_pos = ImGui::GetCursorStartPos();
		const ImVec2 offset = ImVec2(win_pos.x + cursor_pos.x, win_pos.y + cursor_pos.y);
		const ImVec2 scroll = ImVec2(ImGui::GetScrollX(), ImGui::GetScrollY());
		
		ImVec2 hack_min = ImVec2((win_pos.x + ImGui::GetWindowSize().x * 0.5f) - (content_width * 0.5f), root_offset_y + offset.y);
		//ImGui::SetCursorPos(hack_min);
		//ImGui::Button("ex button", ImVec2(content_width, content_height));

		const ImVec2 node_size(node_width, node_height);
		//Draw node box
		std::function<void(const vx::BVHTree<AABB>::NodeID&, float, int)> draw_node =
			[&](const vx::BVHTree<AABB>::NodeID id, float x, int depth) -> void
			{
				if (id == vx::BVHTree<AABB>::kInvalidNode) return;
				const vx::BVHTree<AABB>::Node* n = tree->GetNode(id);

				//Draw node text
				//ImVec2 pos = ImVec2(win_pos.x + x, win_pos.y + depth * node_spacing_y);
				//ImVec2 pos = ImVec2(offset.x + x, offset.y + depth * (node_height + vertical_spacing));
				ImVec2 pos = ImVec2(offset.x + x - scroll.x, offset.y + depth * (node_height + vertical_spacing) - scroll.y);
				ImU32 col = ImColor(n->IsLeaf() ? ImVec4(0.3f, 0.9f, 0.3f, 1.0f) : ImVec4(0.4f, 0.6f, 1.0f, 1.0f));

				if (n->parent == vx::BVHTree<AABB>::kInvalidNode)
					col = ImColor(ImVec4(0.9f, 0.1f, 0.3f, 1.0f));

				//draw box 
				ImVec2 rect_min = pos;
				ImVec2 rect_max = ImVec2(pos.x + node_size.x, pos.y + node_size.y);
				draw_list->AddRectFilled(rect_min, rect_max, col, 4.0f);
				draw_list->AddRect(rect_min, rect_max, IM_COL32_WHITE, 4.0f);
				int p = (n->parent == vx::BVHTree<AABB>::kInvalidNode) ? -1 : n->parent;
				int c0 = (n->children[0] == vx::BVHTree<AABB>::kInvalidNode) ? -1 : n->children[0];
				int c1 = (n->children[1] == vx::BVHTree<AABB>::kInvalidNode) ? -1 : n->children[1];
				draw_list->AddText(ImVec2(pos.x + 5, pos.y + 5), IM_COL32_WHITE, ("D: " + std::to_string(depth) +
					"\nID: " + std::to_string(id) +
					",P: " + std::to_string(p) +
					"\nC0: " + std::to_string(c0) + 
					",C1: " + std::to_string(c1) + "\nhas body" + std::to_string(n->body != nullptr)).c_str());
				//get min in window space not screen i.e window_pos - rect_min
				//and consider the x offset 
				x_min = std::min(x_min, rect_min.x - win_pos.x);
				y_min = std::min(y_min, rect_min.y - win_pos.y);

				//draw children 
				if (n->IsInternal())
				{
					int left_count = leaves_count(n->children[0]);
					int right_count = leaves_count(n->children[1]);
					//float total_width = static_cast<float>(left_count + right_count) * node_spacing_x * 0.5f;
					float total_width = static_cast<float>(left_count + right_count) * (node_width + horizontal_spacing);

					ImVec2 parent_center = ImVec2(pos.x + node_size.x * 0.5f, pos.y + node_size.y);

					if (n->children[0])
					{
						//ImVec2 child_pos = ImVec2(x - total_width * 0.5f, (depth + 1) * node_spacing_y);
						//ImVec2 child_center = ImVec2(offset.x + child_pos.x + node_size.x * 0.5f, 
						//	offset.y + child_pos.y);

						//draw_list->AddLine(parent_center, child_center, IM_COL32(200, 200, 200, 255));
						//draw_node(n->children[0], x - total_width * 0.5f, depth + 1);

						float child_x = x - total_width * 0.25f;
						ImVec2 child_center = ImVec2(offset.x + child_x + node_size.x * 0.5f - scroll.x,
										offset.y + (depth + 1) * (node_height + vertical_spacing) - scroll.y);

						draw_list->AddLine(parent_center, child_center, IM_COL32(200, 200, 200, 255));
						draw_node(n->children[0], child_x, depth + 1);
					}

					if (n->children[1])
					{
						//ImVec2 child_pos = ImVec2(x + total_width * 0.5f, (depth + 1) * node_spacing_y);
						//ImVec2 child_center = ImVec2(offset.x + child_pos.x + node_size.x * 0.5f,
						//	offset.y + child_pos.y);

						//draw_list->AddLine(parent_center, child_center, IM_COL32(200, 200, 200, 255));
						//draw_node(n->children[1], x + total_width * 0.5f, depth + 1);

						float child_x = x + total_width * 0.25f;
						ImVec2 child_center = ImVec2(offset.x + child_x + node_size.x * 0.5f - scroll.x,
							offset.y + (depth + 1) * (node_height + vertical_spacing) - scroll.y);

						draw_list->AddLine(parent_center, child_center, IM_COL32(200, 200, 200, 255));
						draw_node(n->children[1], child_x, depth + 1);
					}
				}
			};

		//from draw from root
		//float root_offset_x = content_width * 0.5f;
		float root_offset_x = ImGui::GetWindowSize().x * 0.5f;
		draw_node(root->id, root_offset_x, int(root_offset_y));
		ImGui::EndChild();
	}
	ImGui::End();
	
#pragma endregion
}




void Application::DrawApplyExternalEffectDynamicBody(bool* p_open)
{
	if (!ImGui::Begin("Apply External Effect on Dynamic Body", p_open))
	{
		ImGui::End();
		return;
	}

	ImGui::SeparatorText("App Camera");

	ImGui::DragFloat3("Location", &mCameraConfig.teleportLocation[0], 0.1f);
	ImGui::DragFloat3("Look At", &mCameraConfig.teleportLookAt[0], 0.1f);
	ImGui::Checkbox("Keep View dir", &mCameraConfig.keepViewDir);
	if (ImGui::Button("Teleport"))
	{
		vx::Vec3 pos = vx::Vec3::LoadFloat3Raw(mCameraConfig.teleportLocation);
		vx::Vec3 dir = (vx::Vec3::LoadFloat3Raw(mCameraConfig.teleportLookAt) - pos).Normalise();
		vx::Vec3 up = vx::Vec3::Up();
		vx::Vec3 rt = vx::Vec3::Cross(dir, up).Normalised();
		up = vx::Vec3::Cross(rt, dir);
		Camera::State cam_state = Camera::State(pos, dir, up);
	//	cam_state.pitch = cam_state.orientation.GetEulerAngles().X();
		mCamera.SetState(cam_state);
	}

	ImGui::SeparatorText("External Effect on Dynamic Body");

	
	if (!mPhysicsWorld)
	{
		ImGui::End();
		return;
	}
	/// what to be apply to do 
	/// Apply impluse, force 
	/// 
	/// able to teleport to view location; 
	/// 
	/// select rigidbody 
	/// types 
	/// first dynamic body 
	/// last dynamic body
	/// N dynamic body
	/// 
	/// 
	enum class SelectType : uint8
	{
		First,
		Last,
	};

	constexpr const char* Select_Bodies_Type_Names =
		"First Dynamic Body\0"
		"Last Dynamic Body\0"
		"\0";
	static SelectType type_select;

	static bool new_select = true;
	new_select |= EditorUI::Combo("Selection Config", type_select, Select_Bodies_Type_Names);
	
	static int n_bodies = 1;
	static int last_n_bodies = 1;
	new_select |= ImGui::SliderInt("N - Bodies", &n_bodies, 1, ExternalEffectDynamicBodyInfo::kMaxBodies);
	new_select |= ImGui::SliderInt("Last N - Bodies", &last_n_bodies, 1, ExternalEffectDynamicBodyInfo::kMaxBodies);

	if (new_select)
	{
		mExternalEffectDynamicBodyInfo.ClearSelect();
		int i = (type_select == SelectType::First) ? 0 : int(mPhysicsWorld->Bodies().size() - last_n_bodies);
		vx::BodyID first_selected_body;

		bool found_first = false;
		//for (;i < mPhysicsWorld->GetBodies().size();++i)
		for (size_t steps = 0; steps < mPhysicsWorld->Bodies().size(); i = (i + 1) % mPhysicsWorld->Bodies().size(), ++steps)
		{
			if (mPhysicsWorld->Bodies()[i].IsDynamic())
			{
				auto body = mPhysicsWorld->Bodies()[i];
				///cpu should be able to predicted this, as it done once 
				if (!found_first)
				{
					first_selected_body = body.ID();
					found_first = true;
				}
				//this check is for if this is the first it meant we have looped around
				else if (first_selected_body == body.ID()) break;
				//mExternalEffectDynamicBodyInfo.Add(mPhysicsWorld->GetBodyManager().GetBodyDebugInfo(body));
				mExternalEffectDynamicBodyInfo.AddUnsafe(body.ID());
			}
			if (mExternalEffectDynamicBodyInfo.GetInstanceCount() >= n_bodies || mExternalEffectDynamicBodyInfo.N >= ExternalEffectDynamicBodyInfo::kMaxBodies) break;
		}
	}
	if (ImGui::TreeNode("Debug Target Dynamic Bodies"))
	{
		for (int j = 0; j < mExternalEffectDynamicBodyInfo.GetInstanceCount(); ++j)
		{
			//ImGui::Selectable(mExternalEffectDynamicBodyInfo.selectedBodies[j].name.c_str());
			ImGui::Selectable(mPhysicsWorld->GetBodyManager().GetBodyDebugName(mExternalEffectDynamicBodyInfo.selectedBodies[j]));
		}
		ImGui::TreePop();

	}

	enum class ForceImpluseMode : vx::uint8
	{
		Directional,
		Camera_Axes,
		World_Axes,
	};

	constexpr const char* ApplyForceImpluseMode = 
		"Directional\0"
		"Camera Axes\0"
		"World Axes\0""\0";

	enum class Direction : vx::uint8
	{
		Right,
		Up,
		Forward
	};

	constexpr const char* Axis_Mode_Names =
		"Right\0"
		"Up\0"
		"Forward\0""\0";

	static ForceImpluseMode force_impluse_mode;
	static Direction axis = Direction::Right;

	//int enum_v = int(force_impluse_mode);
	EditorUI::Combo("Apply Force Impluse Mode", force_impluse_mode, ApplyForceImpluseMode);
	if (force_impluse_mode != ForceImpluseMode::Directional)
		EditorUI::Combo("Axis Mode Names", axis, Axis_Mode_Names);

	using Drag_Value_Edit = bool(*)(const char*, float*, float, float, float, const char*, int);

	static const Drag_Value_Edit drag_value_edit[2] =
	{
		&ImGui::DragFloat3,
		&ImGui::DragFloat
	};




	///build matrix
	const vx::Vec3 direction_axes[4][3] =
	{
		/// Directional,
		{
			vx::Vec3(1.0f),
			vx::Vec3(1.0f),
			vx::Vec3(1.0f),
		},
		/// Camera_Axes,
		{
			mCamera.GetRight(),
			mCamera.Up(),
			mCamera.Forward(),
		},
		/// World_Axes,
		{
			vx::Vec3::Right(),
			vx::Vec3::Up(),
			vx::Vec3::Forward(),
		},
		/// Local_Axes
		//hack for now 
		{
			vx::Vec3::Right(),
			vx::Vec3::Up(),
			vx::Vec3::Forward(),
		},
	};

	
	static vx::Vec3 impluse(1.0f);
	static vx::Vec3 force(1.0f);
	int type3 = int(force_impluse_mode != ForceImpluseMode::Directional);
	drag_value_edit[type3]("Impulse", &impluse[0], 0.1f, (0.0f), (0.0f), "%.3f", 0);
	ImGui::SameLine(); 
	if (ImGui::Button("Apply Impluse"))
	{
		vx::Vec3 dir = direction_axes[int(force_impluse_mode)][int(axis)];

		if (force_impluse_mode != ForceImpluseMode::Directional)
			impluse = impluse.SplatX();
		(dir * impluse).Store(mExternalEffectDynamicBodyInfo.impluse);
		mExternalEffectDynamicBodyInfo.pending = true;
	}
	drag_value_edit[type3]("Force", &force[0], 0.1f, (0.0f), (0.0f), "%.3f", 0);
	ImGui::SameLine();
	if (ImGui::Button("Apply Force"))
	{
		vx::Vec3 dir = direction_axes[int(force_impluse_mode)][int(axis)];

		if (force_impluse_mode != ForceImpluseMode::Directional)
			force = force.SplatX();
		(dir * force).Store(mExternalEffectDynamicBodyInfo.force);
		mExternalEffectDynamicBodyInfo.pending = true;
	}
	if (ImGui::Button("Apply Impluse & Force"))
	{
		vx::Vec3 dir = direction_axes[int(force_impluse_mode)][int(axis)];

		if (force_impluse_mode != ForceImpluseMode::Directional)
		{
			impluse = impluse.SplatX();
			force = force.SplatX();
		}
		(dir * impluse).Store(mExternalEffectDynamicBodyInfo.impluse);
		(dir * force).Store(mExternalEffectDynamicBodyInfo.force);
		mExternalEffectDynamicBodyInfo.pending = true;
	}

	if (ImGui::TreeNode("Debug"))
	{
		ImGui::Text("Direction Axis: %s", direction_axes[int(force_impluse_mode)][int(axis)].ToString().c_str());

		
		ImGui::TreePop();
	}
	
	ImGui::End(); //<-- if (!ImGui::Begin("Apply External Effect on Dynamic Body", p_open))
}

void Application::CreateNewPhysicsBodyWindow()
{

	if(ImGui::Begin("Create New Physics Body", &mNewPhyObjectSettings.openWindow))
	{
		constexpr const char* type_names[] = { "Body", "Particle" };
		int curr_type = static_cast<int>(mNewPhyObjectSettings.type);
		if (ImGui::Combo("Type", &curr_type, type_names, IM_ARRAYSIZE(type_names)))
			mNewPhyObjectSettings.type = static_cast<CreatePhysicsObjectSettings::Type>(curr_type);

		ImGui::Checkbox("Allow key held", &mNewPhyObjectSettings.allowKeyHeld);

		ImGui::Checkbox("Pause On Shoot", &mNewPhyObjectSettings.pauseOnShoot);
		ImGui::Checkbox("Show Spawn Preview", &mNewPhyObjectSettings.showSpawnPreview);

		//ImGui::SeparatorText("New Physics Body");
		if (mNewPhyObjectSettings.type == CreatePhysicsObjectSettings::Type::Body)
		{
			constexpr const char* sp_type_names[] = { "Sphere", "Box", "Capsule"};
			int curr_sp_type = static_cast<int>(mNewPhyObjectSettings.bodyShape);
			if (ImGui::Combo("Body Shape Type", &curr_sp_type, sp_type_names, IM_ARRAYSIZE(sp_type_names)))
			{
				mNewPhyObjectSettings.bodyShape = static_cast<vx::ShapeType>(curr_sp_type);
				///alway reset when shape type change to prevent bugs 
				mNewPhyObjectSettings.halfExtents = Float3{ 0.5f };
				switch (mNewPhyObjectSettings.bodyShape)
				{
				case vx::ShapeType::Sphere:
					mNewPhyObjectSettings.inertia = vx::BodySettings::UnitSphereinteriatensor();
					mNewPhyObjectSettings.halfExtents = Float3{ 0.5f };
					break;
				case vx::ShapeType::Box:
					mNewPhyObjectSettings.inertia = vx::BodySettings::UnitBoxinteriatensor();
					mNewPhyObjectSettings.halfExtents = Float3{ 0.5f };
					break;
				case vx::ShapeType::Capsule:
					mNewPhyObjectSettings.inertia = vx::BodySettings::UnitCapsuleinteriatensor();
					mNewPhyObjectSettings.halfExtents = Float3{ 0.5f, 1.0f, 0.5f };// convert to the actual half extent along y
					break;
				default:
					break;
				}
	
			}

			ImGui::SliderInt("Count", (int*)&mNewPhyObjectSettings.count, 1, 50);

			bool updated_halfextent = false;
			switch (mNewPhyObjectSettings.bodyShape)
			{
			case vx::ShapeType::Sphere: 
				updated_halfextent |= ImGui::DragFloat("Radius (m)", &mNewPhyObjectSettings.halfExtents[0], 0.1f, 0.0f);
				break;
			case vx::ShapeType::Box: 
				updated_halfextent |= ImGui::DragFloat3("Half Extents", &mNewPhyObjectSettings.halfExtents[0], 0.1f, 0.0f);
				break;
			case vx::ShapeType::Capsule: 
				updated_halfextent |= ImGui::DragFloat("Radius (m)", &mNewPhyObjectSettings.halfExtents[0], 0.1f, 0.0f);
				
				updated_halfextent |= ImGui::DragFloat("Half Capsule height (m)", &mNewPhyObjectSettings.halfExtents[1], 0.1f, 0.0f);
				break;
			default:
				VX_LOG_WARN("UNKNOWN Create Shape type!!!");
				ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "UNKNOWN Create Shape type!!!");
				break;

			}

			if (updated_halfextent)
			{
				vx::Clamp(mNewPhyObjectSettings.halfExtents.x, 0.0f, mNewPhyObjectSettings.halfExtents.x);
				vx::Clamp(mNewPhyObjectSettings.halfExtents.y, 0.0f, mNewPhyObjectSettings.halfExtents.y);
				vx::Clamp(mNewPhyObjectSettings.halfExtents.z, 0.0f, mNewPhyObjectSettings.halfExtents.z);
			}




			ImGui::Checkbox("Apply Impluse and initial velocity", &mNewPhyObjectSettings.applyImpulseAndVel);
			ImGui::DragFloat("Impulse (kg m/s)", &mNewPhyObjectSettings.impulse);
			ImGui::DragFloat("Initial Velocity", &mNewPhyObjectSettings.initialLinearVelocity);
			if(mNewPhyObjectSettings.spawnFromView)
			{
				EditorUI::HelpInformation("Spawns at origin");
				ImGui::SameLine();
			}
			ImGui::Checkbox("Shoot from view", &mNewPhyObjectSettings.spawnFromView);
			ImGui::SliderFloat("Offset from view", &mNewPhyObjectSettings.offsetFromView, 0.0f, 20.0f);
			
			ImGui::Spacing();
			ImGui::DragFloat("Density (kg/m^3)", &mNewPhyObjectSettings.density, 0.0f);
			ImGui::Checkbox("Override Mass WIP", &mNewPhyObjectSettings.overrideMasses);
			if(mNewPhyObjectSettings.overrideMasses)
			{
				ImGui::SliderFloat("Mass (kg)", &mNewPhyObjectSettings.mass, 0.0f, 200.0f);
				ImGui::DragFloat3("Inertia Tensor ", &mNewPhyObjectSettings.inertia[0]);
				ImGui::Checkbox("Multiply Inertia Tensor with Mass, for final Inertia", &mNewPhyObjectSettings.multiplyInertiaTensor_Mass);
			}
			ImGui::SliderFloat("Linear Damping", &mNewPhyObjectSettings.damping, 0.0f, 1.0f);
			ImGui::SliderFloat("Angular Damping", &mNewPhyObjectSettings.angularDamping, 0.0f, 1.0f);

			ImGui::Spacing();
			ImGui::SliderFloat("Friction Coeff", &mNewPhyObjectSettings.friction, 0.0f, 1.0f);
			ImGui::SliderFloat("Restitution Coeff", &mNewPhyObjectSettings.restitution, 0.0f, 1.0f);
			ImGui::Checkbox("Dynamic", &mNewPhyObjectSettings.isDynamic);
		}

		if (mNewPhyObjectSettings.type == CreatePhysicsObjectSettings::Type::Particle)
		{
			ImGui::Checkbox("Attach With Last Particle", &mNewPhyObjectSettings.attachWithLast);
			ImGui::Separator();
			ImGui::SeparatorText("Last Particle Anchor");
			ImGui::Checkbox("Make New Particle an Anchor", &mNewPhyObjectSettings.newAsAnchor);
			if (mLastAnchor)
			{
				vx::Vec3 pos = mLastAnchor->mPosition;
				if (ImGui::DragFloat3("mPosition: %s", &pos[0], 0.01f))
					mLastAnchor->mPosition = pos;
			}
		}
	}
	ImGui::End();
}



static void bind_texture_sampler(const ImDrawList* /*parent_list*/, const ImDrawCmd* cmd)
{
	struct SamplerHandle
	{
		uint32_t sampler;
	};

	SamplerHandle* handle = (SamplerHandle*)cmd->UserCallbackData;
	if (!handle)return;
	glBindSampler(0, handle->sampler);
}



void Application::DrawUIRendererResourcesPanel(bool* p_open)
{
	vx::Vec2 pos;
	vx::Vec2 _size;
	mUI.ResolvePanelPosSize(450, 900, pos, _size, EditorUI::PanelScreenAnchor::TopLeft, 1.0f / vx::Vec2(4.0f, 2.0f));
	ImGui::SetNextWindowPos(ImVec2(pos[0], pos[1]), ImGuiCond_Appearing);
	ImGui::SetNextWindowSize(ImVec2(_size[0], _size[1]), ImGuiCond_Appearing);

	if(ImGui::Begin("Renderer Resources", p_open))
	{
		//ImVec2 win_size = ImGui::GetWindowSize();
		//float target_img_width = win_size.x * 0.75f;
		static ImVec2 preview_img_size = ImVec2(200, 200);
		static bool unified_size = true;
		ImGui::Text("Image Size");
		//ImVec2 size = ImGui::GetItemRectSize();
		ImVec2 size = ImGui::GetItemRectSize();


		ImGui::SameLine();
		if (ImGui::DragFloat("X", &preview_img_size[0]) && unified_size)
			preview_img_size.y = preview_img_size.x;
		ImGui::InvisibleButton("##", size);
		ImGui::SameLine();
		if (ImGui::DragFloat("Y", &preview_img_size[1]) && unified_size)
			preview_img_size.x = preview_img_size.y;
		ImGui::SameLine();  ImGui::Checkbox("Unified Size", &unified_size);


		static vx::Vec2 img_uv0 = vx::Vec2(0.0f, 1.0f);
		static vx::Vec2 img_uv1 = vx::Vec2(1.0f, 0.0f);
		ImGui::DragFloat2("Image UV0", &img_uv0[0], 0.1f);
		ImGui::DragFloat2("Image UV1", &img_uv1[0], 0.1f);

		static float scale = 1.0f;
		if (ImGui::SliderFloat("Scale", &scale, 0.0, 5.0f, "%.2f"))
			scale = Max(0.0f, scale);


		/////new 
		vx::Vec2 uv_center = (img_uv0 + img_uv1) * 0.5f;
		static float zoom = 1.0f;
		zoom = scale;
		zoom = Clamp(zoom, 0.1f, 10.0f);
		float half_size = (img_uv0.X() - img_uv1.X()) * 0.5f / zoom;

		static ImVec4 img_border_col = ImVec4(1, 1, 1, 1);

		struct SamplerHandle
		{
			uint32_t sampler;
		};

		static SamplerHandle handle{ mRenderer.GetASampler()->ID() };

		ImDrawList* dl = ImGui::GetWindowDrawList();
		dl->AddCallback(bind_texture_sampler, &handle);

		std::function<void(const Texture* tex, vx::uint32 item_table_no)> draw_texture =
			[&](const Texture* tex, vx::uint32 item_table_no)
			{
				//ImVec2 _img_uv0 = ImVec2(img_uv0.X() * scale, img_uv0.Y() * scale);
				//ImVec2 _img_uv1 = ImVec2(img_uv1.X() * scale, img_uv1.Y() * scale);

				ImVec2 _img_uv0 = ImVec2(uv_center.X() - half_size, uv_center.Y() - half_size);
				ImVec2 _img_uv1 = ImVec2(uv_center.X() + half_size, uv_center.Y() + half_size);

				ImVec2 _img_size = preview_img_size;
				_img_size.y *= static_cast<float>(tex->Height()) / static_cast<float>(tex->Width());
				ImGui::TableSetColumnIndex(0);
				ImGui::Text("%d", item_table_no);
				ImGui::TableSetColumnIndex(1);
				ImGui::Text("%s, GPU ID: %d", tex->DebugName().data(), tex->ID());
				ImGui::SameLine();
				ImGui::TableSetColumnIndex(2);
				ImGui::Image((ImTextureID)(intptr_t)tex->ID(), _img_size,
					_img_uv0, _img_uv1,
					ImVec4(1, 1, 1, 1), img_border_col);
			};

		ImGuiTableFlags imgui_flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable;
		ImGui::BeginTable("table test", 3, imgui_flags);

		//float img_padding = 1.0f;
		ImGui::TableSetupColumn("##", ImGuiTableColumnFlags_WidthFixed);
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableSetupColumn("Texture", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableHeadersRow();




		//std::vector<int> test = { 42, 2424, 4241, 43124 };
		//for (auto it = test.begin(); it != test.end(); ++it)
		//{
		//	std::cout << "value it: " << *it << std::endl;
		//}


		int table_no = 1;



		//best way tabulate

		//Texture* p_tex = mRenderer.GetTextures();
		//ImGui::TableNextRow();
		//draw_texture(p_tex->GetDebugName().data(), p_tex->ID(), table_no++);
		//ImGui::TableNextRow();
		//draw_texture(p_tex->GetDebugName().data(), p_tex->ID(), table_no++);

		auto& textures = mRenderer.GetTextures();
		for (auto it = textures.begin(); it != textures.end(); ++it)
		{
			ImGui::TableNextRow();
			draw_texture(*it, table_no++);
		}

		//ImGui::Separator();
		ImGui::EndTable();
	}
	ImGui::End();
}

void Application::RenderingSettingWindow(bool* p_open)
{
	if (ImGui::Begin("Rendering Settings", p_open))
	{
		EditorUI::ColourEdit4("Render Buffer Clear Colour", mRenderClearColour);

		if (ImGui::TreeNodeEx("Rendering", EditorUI::kTreeNodeFlags))
		{
			auto Render_Inst_Ops = [](RenderInstanceFlags& flags)
				{
					ImGui::CheckboxFlags("Cast Shadow", (vx::uint32*)&flags, vx::uint32(RenderInstanceFlags::CastShadow));
					ImGui::CheckboxFlags("Receive Shadow", (vx::uint32*)&flags, vx::uint32(RenderInstanceFlags::ReceiveShadow));
					ImGui::CheckboxFlags("Use Texture", (vx::uint32*)&flags, vx::uint32(RenderInstanceFlags::UseTexture));
					ImGui::CheckboxFlags("Wireframe", (vx::uint32*)&flags, vx::uint32(RenderInstanceFlags::Wireframe));
				};

			RenderInstanceFlags* render_inst_flags[4] =
			{
				&mPhysicsRenderSettings.sphereInstanceFlags,
				&mPhysicsRenderSettings.boxInstanceFlags,
				&mPhysicsRenderSettings.capsuleInstanceFlags,
				&mPhysicsRenderSettings.planeInstanceFlags,
			};
			static constexpr const char* render_inst_names[4] =
			{
				"Sphere Render Options",
				"Box Render Options",
				"Capsule Render Options",
				"Plane Render Options",
			};
			for (int i = 0; i < 4; ++i)
			{
				//const char* name = render_inst_names[i];
				ImGui::PushID(&render_inst_names[i]);
				if (ImGui::TreeNodeEx(render_inst_names[i], EditorUI::kTreeNodeFlags))
				{
					Render_Inst_Ops(*render_inst_flags[i]);
					ImGui::TreePop();
				}
				ImGui::PopID();
			}

			{
				EditorUI::ScopePushItemWidth width(EditorUI::kSliderWidth);
				EditorUI::Combo("Physics Text Alignment", mPhysicsRenderSettings.textAlignment, kTextAlignmentModelNames);
			}
			EditorUI::SliderFloat("Physics Text Scale", &mPhysicsRenderSettings.textScale, 0.0001f, 0.1f, "%.5f");
			ImGui::Checkbox("Physics Use Dynamic Scale", &mPhysicsRenderSettings.useTestDynamicScale);
			float debug_gizmos_width = mDebugGizmos->GetLineWidth();
			if (EditorUI::SliderFloat("Debug Gizmos Width", &debug_gizmos_width, 0.01f, 4.0f))
				mDebugGizmos->SetLineWidth(debug_gizmos_width);
			ImGui::Checkbox("Draw World Axes at Origin", &mPhysicsRenderSettings.drawWorldAxes);
			EditorUI::DragFloat("World Axes Length", &mPhysicsRenderSettings.worldAxesLength, 0.01f, 150.0f);
			ImGui::TreePop();
		}

		//ImGui::Spacing();
		if (ImGui::TreeNodeEx("Lighting", EditorUI::kTreeNodeFlags))
		{
			ImGui::Text("Directional Lighting");
			DrawUI_LightingPanel();
			ImGui::TreePop();
		}
		if (ImGui::TreeNodeEx("Shadow", EditorUI::kTreeNodeFlags))
		{
			auto* p_shadow_data = mRenderer.ShadowDataPtr();
			EditorUI::DragFloat("View Near offset", &p_shadow_data->zNearOffset, 0.005f);
			EditorUI::DragFloat("View Offset", &p_shadow_data->distance, 0.05f);
			EditorUI::SliderFloat("View frustum split depth", &p_shadow_data->split_depth, 0.01f, 1.0f);
			if (!p_shadow_data->HasOriginQuery())
				ImGui::DragFloat3("View Origin", &p_shadow_data->origin[0], 0.1f);
			else
				ImGui::TextColored(ImVec4(0.1f, 0.8f, 0.2f, 1.0f), "Dynamic Origin, try modifing offset instead");
			ImGui::TreePop();
		}
	}
	ImGui::End();
}

void Application::PhysicsIslandCoordImGuiWindow()
{
	if (mPhysicsWorld == nullptr) return;

	

	const float half_screen_sizeX = float(mWindow.Width()) * 0.75f;
	const float half_screen_sizeY = float(mWindow.Height()) * 0.5f;
	if (mUI.BeginPanel("Island Coordinator WIP", &mPhysicsUIPanels.islandCoord,
		half_screen_sizeX, half_screen_sizeY, EditorUI::PanelScreenAnchor::BottomLeft,
		vx::Vec2(0.75f, 0.5f), ImGuiWindowFlags_NoBackground))
	{
		ImGui::Text("Bodies Active count: %d", mPhysicsWorld->GetBodyManager().NumActiveBodies());
		ImGui::Text("Islands count: %d", mPhysicsWorld->GetIslandCoordinator()->IslandCount());

		ImGui::BeginTabBar("#Physics Config & Debug");

		if (ImGui::BeginTabItem("Builder"))
		{
			PhysicsIslandCoordBuilderTab();
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Splitter"))
		{
			PhysicsIslandCoordSplitterTab();
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();

	}
	ImGui::End();
}

void Application::PhysicsIslandCoordBuilderTab()
{
	uint32 body_active_count = mPhysicsWorld->GetBodyManager().NumActiveBodies();
	//ImGui::Text("Island cache active count: %d", mPhysicsWorld->mIslandCoordinator->mActiveCount);

	auto& island_idxs = mPhysicsWorld->GetIslandCoordinator()->IslandsIndicesUnsorted();
	const auto& body_link_idxs = mPhysicsWorld->GetIslandCoordinator()->ActiveBodyLinkIndices();

	//for (uint32 i = 0; i < body_active_count; ++i)
	//{
	//	ImGui::Text("%d | %d | %d", i, body_link_idxs[i].load(), island_idxs[i]);
	//}

	if (ImGui::TreeNodeEx("Bodies With Island", EditorUI::kTreeNodeFlags))
	{
		if (ImGui::BeginTable("table1", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			// Display headers so we can inspect their interaction with borders
			// (Headers are not the main purpose of this section of the demo, so we are not elaborating on them now. See other sections for details)
			//if (display_headers)
			{
				ImGui::TableSetupColumn("Body in active index");
				ImGui::TableSetupColumn("Body Links to");
				ImGui::TableSetupColumn("Island");
				ImGui::TableHeadersRow();
			}

			for (size_t i = 0; i < size_t(body_active_count); ++i)
			{
				ImGui::TableNextRow();

				uint32 data[3] = { uint32(i), body_link_idxs[i].load(), island_idxs[i] };
				for (size_t column = 0; column < 3; column++)
				{
					ImGui::TableSetColumnIndex(int(column));
					ImGui::Text("%d", data[column]);
				}
			}
			ImGui::EndTable();
		}
		ImGui::TreePop();
	}


	if (ImGui::TreeNodeEx("Bodies With Island Sorted", EditorUI::kTreeNodeFlags))
	{
		StackString txt("If constraints manifold consistency is enabled;\n");
		txt << "And bodies is almost at rest attemping to go to sleep \n";
		txt << "Body ID should be consistency across steps(frames) \n";
		txt << "Solver Body Index might keep changing across steps; \n";
		ImGui::Text("%s", txt.Data());
		txt.Clear();
		txt << "As it depends on thread GetOrCreateSolverBody order in multithreading; \n";
		txt << "which is fine Solver bodies are slot based temporary data; \n";
		txt << "A caveat when a body slightly close to another island; \n";
		ImGui::Text("%s", txt.Data());
		txt.Clear();
		txt << "this body might oscillate bouncing from one island to another; \n";
		txt << "But if so it usually mentain it solt/index in respective islands; \n";
		ImGui::Text("%s", txt.Data());
		//txt << "; \n";
		if (ImGui::BeginTable("table2", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			// Display headers so we can inspect their interaction with borders
			// (Headers are not the main purpose of this section of the demo, so we are not elaborating on them now. See other sections for details)
			//if (display_headers)
			{
				ImGui::TableSetupColumn("Colour");
				ImGui::TableSetupColumn("No");
				ImGui::TableSetupColumn("Body ID");
				ImGui::TableSetupColumn("Solver Body Index");
				ImGui::TableSetupColumn("In active index");
				ImGui::TableSetupColumn("Island index");
				ImGui::TableHeadersRow();
			}

			const auto& body_island = mPhysicsWorld->GetIslandCoordinator()->BodyIDIslands();

			vx::uint32 _island_idx = 0xffffffff;
			//VX_ASSERT(body_island->IsValid()); /// first body needs to be valid
			if (body_island->IsValid())
			{
				for (size_t i = 0; i < size_t(body_active_count); ++i)
				{

					auto& body = mPhysicsWorld->GetBodyManager().GetBody(body_island[i]);

					/// new colour style needs to be pushed before Table row
					if (_island_idx != body.GetIslandIndex())
						_island_idx = body.GetIslandIndex();

					ImGui::TableNextRow();

					vx::Colour col = vx::Colour::RandomColour(_island_idx);

					uint32 data[5] =
					{
						uint32(i),
						body.ID().ID(),
						mPhysicsWorld->GetIslandCoordinator()->SolverBodyIndexIslands()[i].Value(),
						body.GetIndexInActiveBodies(),
						body.GetIslandIndex()
					};

					ImGui::TableSetColumnIndex(0);
					ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
					ImGui::ColorButton("##", _col);
					for (int column = 1; column < 6; column++)
					{
						ImGui::TableSetColumnIndex(column);
						ImGui::Text("%d", data[column - 1]);
					}
				}

			}
			ImGui::EndTable();
		}
		ImGui::TreePop();
	}




	if (ImGui::TreeNodeEx("Contact Island", EditorUI::kTreeNodeFlags))
	{
		if (ImGui::BeginTable("table3", 2, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			// Display headers so we can inspect their interaction with borders
			// (Headers are not the main purpose of this section of the demo, so we are not elaborating on them now. See other sections for details)
			//if (display_headers)
			{
				ImGui::TableSetupColumn("No");
				ImGui::TableSetupColumn("Constraint Index Linked to");
				ImGui::TableHeadersRow();
			}

			if (mPhysicsWorld->GetIslandCoordinator()->ContactConstraintBodyLinkIndices())
			{
				uint32 constraint_count = mPhysicsWorld->ContactConstraintSolverStats().numContactConstraints;
				for (size_t i = 0; i < size_t(constraint_count); ++i)
				{
					ImGui::TableNextRow();
					uint32 data[2] =
					{
						uint32(i),
						mPhysicsWorld->GetIslandCoordinator()->ContactConstraintBodyLinkIndices()[i]
					};
					for (int column = 0; column < 2; column++)
					{
						ImGui::TableSetColumnIndex(column);
						ImGui::Text("%d", data[column]);
					}
				}
			}

			ImGui::EndTable();
		}
		ImGui::TreePop();
	}



	if (ImGui::TreeNodeEx("Contact and Body Island with Island sort", EditorUI::kTreeNodeFlags))
	{
		if (ImGui::BeginTable("table4", 7, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			// Display headers so we can inspect their interaction with borders
			// (Headers are not the main purpose of this section of the demo, so we are not elaborating on them now. See other sections for details)
			//if (display_headers)
			{
				ImGui::TableSetupColumn("Colour");
				ImGui::TableSetupColumn("No");
				ImGui::TableSetupColumn("Constraint Index");
				ImGui::TableSetupColumn("Lowest Body ID");
				ImGui::TableSetupColumn("Body A active index");
				ImGui::TableSetupColumn("Body B active index");
				ImGui::TableSetupColumn("Island index");
				ImGui::TableHeadersRow();
			}

			uint32 table_item_count = 0;
			for (uint32 island = 0; island < mPhysicsWorld->GetIslandCoordinator()->IslandCount(); ++island)
			{
				vx::IslandCoordinator::IslandRange<uint32> constraint_island = mPhysicsWorld->GetIslandCoordinator()->ContactConstraintIndicesIslandRange(island);

				if (constraint_island.first == nullptr) continue;//should break

				vx::Colour col = vx::Colour::RandomColour(island);

				for (const uint32* constraint_idx = constraint_island.first; constraint_idx < constraint_island.last; ++constraint_idx)
				{

					ImGui::TableNextRow();

					ImGui::TableSetColumnIndex(0);
					ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
					ImGui::ColorButton("##", _col);

					const auto& constraint_body_link = mPhysicsWorld->GetIslandCoordinator()->ContactConstraintBodyLinkIndices();
					//auto& body_active_indices = mPhysicsWorld->mIslandCoordinator->mActiveBodyLinkIndices;

					//uint32 body_active_idx = body_active_indices[constraint_body_link[*constraint_idx]];
					uint32 body_active_idx = constraint_body_link[*constraint_idx];


					vx::ContactConstraintSolver::ContactConstraint* constraint = mPhysicsWorld->ContactConstraintCoordinator()->GetContactConstraint(*constraint_idx);
					BodyID id_a = mPhysicsWorld->GetConstraintSolver()->GetSolverBody(constraint->BodyA()).bodyID;
					BodyID id_b = mPhysicsWorld->GetConstraintSolver()->GetSolverBody(constraint->BodyB()).bodyID;

					auto& bodyA = mPhysicsWorld->GetBodyManager().GetBody(id_a);
					auto& bodyB = mPhysicsWorld->GetBodyManager().GetBody(id_b);


					uint32 data[6] =
					{
						table_item_count++,
						*constraint_idx,
						/// bodies might have attempted to go to sleep; it would create miss match in debug value in terms of index matching 
						//(body_active_idx < mPhysicsWorld->GetBodyManager().GetNumActiveBodies()) ? mPhysicsWorld->GetBodyManager().GetActiveBodyID(body_active_idx).ID() : int(BodyID::kInvalidID),
						//(body_active_idx < mPhysicsWorld->GetBodyManager().GetNumActiveBodies()) ? mPhysicsWorld->GetBodyManager().GetActiveBodyID(body_active_idx).ID() : int(BodyID::kInvalidID),
						body_active_idx,
						bodyA.GetIndexInActiveBodies(),
						bodyB.GetIndexInActiveBodies(),
						island
					};
					for (int column = 1; column < 7; column++)
					{
						ImGui::TableSetColumnIndex(column);
						ImGui::Text("%d", data[column - 1]);
					}
				}

			}
			ImGui::EndTable();
		}
		ImGui::TreePop();
	}


	if (ImGui::TreeNodeEx("Non Contact constraint Island", EditorUI::kTreeNodeFlags))
	{
		if (ImGui::BeginTable("table5", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			// Display headers so we can inspect their interaction with borders
			// (Headers are not the main purpose of this section of the demo, so we are not elaborating on them now. See other sections for details)
			//if (display_headers)
			{
				ImGui::TableSetupColumn("Colour");
				ImGui::TableSetupColumn("No");
				ImGui::TableSetupColumn("Constraint Row Index");
				ImGui::TableHeadersRow();
			}

			uint32 table_item_count = 0;
			for (uint32 island = 0; island < mPhysicsWorld->GetIslandCoordinator()->IslandCount(); ++island)
			{
				vx::IslandCoordinator::IslandRange<uint32> constraint_island = mPhysicsWorld->GetIslandCoordinator()->IslandNonContactConstraintRowIndicesRange(island);

				if (constraint_island.first == nullptr) continue;//should break

				vx::Colour col = vx::Colour::RandomColour(island);

				for (const uint32* constraint_idx = constraint_island.first; constraint_idx < constraint_island.last; ++constraint_idx)
				{
					ImGui::TableNextRow();

					ImGui::TableSetColumnIndex(0);
					ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
					ImGui::ColorButton("##", _col);

					uint32 data[2] =
					{
						table_item_count++,
						*constraint_idx,
					};
					for (int column = 1; column < 3; column++)
					{
						ImGui::TableSetColumnIndex(column);
						ImGui::Text("%d", data[column - 1]);
					}
				}
			}

			ImGui::EndTable();
		}
		ImGui::TreePop();
	}




	/////////////////////////////////////////////////////////////////////////////////////
	/// Islands Constraint Count
	/////////////////////////////////////////////////////////////////////////////////////
	if (ImGui::TreeNodeEx("Islands Constraint Count", EditorUI::kTreeNodeFlags))
	{
		vx::uint32 island_count = mPhysicsWorld->GetIslandCoordinator()->IslandCount();

		if (island_count > 0)
			ImGui::Text("Island count: %d", island_count);
		else
			ImGui::TextColored(ImVec4(1, 0, 0, 1), "No Active Islands");

		if (ImGui::BeginTable("table0", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			{
				ImGui::TableSetupColumn("No");
				ImGui::TableSetupColumn("Island");
				ImGui::TableSetupColumn("Contact Constraint");
				ImGui::TableSetupColumn("Non Contact Constraint");
				ImGui::TableSetupColumn("Total Constraint");
				ImGui::TableHeadersRow();
			}
			for (vx::uint32 island = 0; island < island_count; ++island)
			{
				vx::IslandCoordinator::IslandRange<uint32> contact_island = mPhysicsWorld->GetIslandCoordinator()->ContactConstraintIndicesIslandRange(island);
				vx::IslandCoordinator::IslandRange<uint32> non_contact_island = mPhysicsWorld->GetIslandCoordinator()->IslandNonContactConstraintRowIndicesRange(island); ///later its better to get actual constraint

				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);
				ImGui::Text("%d", island);

				ImGui::TableSetColumnIndex(1);
				ImGui::Text("island%d ", island);

				vx::Colour col = vx::Colour::RandomColour(island);
				ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
				ImGui::SameLine();
				ImGui::ColorButton("##", _col);

				uint32 constraint_count = 0;
				if (contact_island.Valid())
					constraint_count += contact_island.Size();

				ImGui::TableSetColumnIndex(2);
				ImGui::Text("%d", constraint_count);

				if (non_contact_island.Valid())
					constraint_count += non_contact_island.Size();

				ImGui::TableSetColumnIndex(3);
				ImGui::Text("%d", (non_contact_island.Valid() ? non_contact_island.Size() : 0));

				ImGui::TableSetColumnIndex(4);
				ImGui::Text("%d", constraint_count);
			}

			ImGui::EndTable();
		}

		ImGui::Text("Sorted Islands");
		if (ImGui::BeginTable("table1", 5, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			{
				ImGui::TableSetupColumn("No");
				ImGui::TableSetupColumn("Island");
				ImGui::TableSetupColumn("Contact Constraint");
				ImGui::TableSetupColumn("Non Contact Constraint");
				ImGui::TableSetupColumn("Total Constraint");
				ImGui::TableHeadersRow();
			}
			for (vx::uint32 i = 0; i < island_count; ++i)
			{
				uint32 island = mPhysicsWorld->GetIslandCoordinator()->SortedIslandIndices()[i];
				vx::IslandCoordinator::IslandRange<uint32> contact_island = mPhysicsWorld->GetIslandCoordinator()->ContactConstraintIndicesIslandRange(island);
				vx::IslandCoordinator::IslandRange<uint32> non_contact_island = mPhysicsWorld->GetIslandCoordinator()->IslandNonContactConstraintRowIndicesRange(island); ///later its better to get actual constraint

				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);
				ImGui::Text("%d", i);

				ImGui::TableSetColumnIndex(1);
				ImGui::Text("island%d ", island);

				vx::Colour col = vx::Colour::RandomColour(island);
				ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
				ImGui::SameLine();
				ImGui::ColorButton("##", _col);

				uint32 constraint_count = 0;
				if (contact_island.Valid())
					constraint_count += contact_island.Size();

				ImGui::TableSetColumnIndex(2);
				ImGui::Text("%d", constraint_count);

				if (non_contact_island.Valid())
					constraint_count += non_contact_island.Size();

				ImGui::TableSetColumnIndex(3);
				ImGui::Text("%d", (non_contact_island.Valid() ? non_contact_island.Size() : 0));

				ImGui::TableSetColumnIndex(4);
				ImGui::Text("%d", constraint_count);
			}

			ImGui::EndTable();
		}

		ImGui::TreePop();
	}


}

void Application::PhysicsIslandCoordSplitterTab()
{

	if (mPhysicsWorld->GetIslandCoordinator()->IslandCount() < 0)
	{
		ImGui::TextColored(ImVec4(1, 0, 0, 1), "No Active Islands");
		return;
	}

	ImGui::Text("Large Island Split Treashold: %d", vx::IslandCoordinator::Splitter::kLargeIslandSpitThreshold);
	/////////////////////////////////////////////////////////////////////////////////////
	/// Per Island Splitted Bodies
	/////////////////////////////////////////////////////////////////////////////////////
	if (ImGui::TreeNodeEx("Per Island Splitted Bodies", EditorUI::kTreeNodeFlags))
	{
		ImGui::Text("Note: Static Bodies are ignored during binning");

		if (ImGui::BeginTable("table0", 17, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			// Display headers so we can inspect their interaction with borders
			// (Headers are not the main purpose of this section of the demo, so we are not elaborating on them now. See other sections for details)
			//if (display_headers)
			{
				//ImGui::TableSetupColumn("No\Bins");
				ImGui::TableSetupColumn(R"(No\Bins)");
				/// bins
				for (vx::uint32 i = 0; i < 16; ++i)
					ImGui::TableSetupColumn((vx::StackString<6>("") << i).Data());

				ImGui::TableHeadersRow();
			}

			/// omit first column 

			//ImGui::TableNextRow();
			//for (vx::uint32 i = 0; i < 16; ++i)
			//{
			//	vx::Colour col = vx::Colour::RandomColour(i);

			//	ImGui::TableSetColumnIndex(1 + i);
			//	ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
			//	ImGui::ColorButton("##", _col);
			//}



			for (uint32 island = 0; island < mPhysicsWorld->GetIslandCoordinator()->IslandCount(); ++island)
			{
				//ImGui::TableNextRow();

				//ImGui::TableSetColumnIndex(0);
				//ImGui::Text("Island %d", island);

				//for (vx::uint32 i = 0; i < 16; ++i)
				//{
				//	vx::Colour col = vx::Colour::RandomColour(i);

				//	ImGui::TableSetColumnIndex(1 + i);
				//	ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
				//	if (island > 0)
				//	{
				//		ImGui::Text("%d:", i);
				//		ImGui::SameLine();
				//	}
				//	ImGui::ColorButton("##", _col);
				//}
				
				if (island > 0)
					ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
				else
					ImGui::TableNextRow();
				
				ImGui::TableSetColumnIndex(0);
				ImGui::Text("Island %d", island);
				for (vx::uint32 i = 0; i < 16; ++i)
				{
					vx::Colour col = vx::Colour::RandomColour(i);

					ImGui::TableSetColumnIndex(1 + i);
					ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
					if (island > 0)
					{
						ImGui::Text("%d:", i);
						ImGui::SameLine();
					}
					ImGui::ColorButton("##", _col);
				}


				vx::IslandCoordinator::IslandRange<vx::BodyID> bodyid_island = mPhysicsWorld->GetIslandCoordinator()->IslandBodyIDsRange(island);

				vx::uint32 curr_body_count = 0;
				for (const BodyID* bodyid = bodyid_island.first; bodyid < bodyid_island.last; ++bodyid)
				{
					if (!bodyid->IsValid()) continue;

					const vx::uint32 island_constraint_grp = mPhysicsWorld->GetBodyManager().GetBody(*bodyid).mIslandConstraintGroupMask;

					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("%d", curr_body_count);
					for (int column = 0; column < 16; column++)
					{
						if (island_constraint_grp & Bit32(column))
						{
							/// omit first 
							ImGui::TableSetColumnIndex(1 + column);
							ImGui::Text("%d", bodyid->ID());
						}
					}

					curr_body_count++;
				}
			}


			ImGui::EndTable();
		}

		ImGui::TreePop();
	}

	/////////////////////////////////////////////////////////////////////////////////////
	/// Per Island Contact Constraint Binned Group (Graph Coloured)
	/////////////////////////////////////////////////////////////////////////////////////
	if (ImGui::TreeNodeEx("Per Island Contact Constraint Binned Group (Graph Coloured)", EditorUI::kTreeNodeFlags))
	{
		static constexpr uint32 k_total_max_bin = vx::IslandCoordinator::Splitter::kMaxBin + 1;
		if (ImGui::BeginTable("table1", k_total_max_bin + 1, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			// Display headers so we can inspect their interaction with borders
			// (Headers are not the main purpose of this section of the demo, so we are not elaborating on them now. See other sections for details)
			//if (display_headers)
			{
				ImGui::TableSetupColumn(R"(No\Bins)");
				/// bins
				for (vx::uint32 i = 0; i < k_total_max_bin; ++i)
					ImGui::TableSetupColumn((vx::StackString<6>("") << i).Data());

				ImGui::TableHeadersRow();
			}

			for (uint32 island = 0; island < mPhysicsWorld->GetIslandCoordinator()->IslandCount(); ++island)
			{
				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);
				ImGui::Text("Island %d", island);

				for (vx::uint32 i = 0; i < 16; ++i)
				{
					vx::Colour col = vx::Colour::RandomColour(i);

					ImGui::TableSetColumnIndex(1 + i);
					ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
					if (island > 0)
					{
						ImGui::Text("%d:", i);
						ImGui::SameLine();
					}
					ImGui::ColorButton("##", _col);
				}

				//could sort with indices 
				vx::IslandCoordinator::IslandRange<vx::uint32> constraint_island_grps[k_total_max_bin] =
				{
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr)
				};

				uint32 largest_bin_count = 0;
				for (uint32 i = 0; i < k_total_max_bin; ++i)
				{
					constraint_island_grps[i] = mPhysicsWorld->GetIslandCoordinator()->GetSplitter().ContactConstraintIndicesIslandRange(island, i);
					if (constraint_island_grps[i].Valid())
						largest_bin_count = vx::Max(constraint_island_grps[i].Size(), largest_bin_count);
				}


				//vx::uint32 curr_body_count = 0;
				for (uint32 i = 0; i < largest_bin_count; ++i)
				{
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("%d", i);

					//constraint at i per bin
					for (uint32 bin_grp = 0; bin_grp < k_total_max_bin; ++bin_grp)
					{
						vx::IslandCoordinator::IslandRange<vx::uint32>& constraint_island_grp = constraint_island_grps[bin_grp];

						if (!constraint_island_grp.Valid() || i >= constraint_island_grp.Size())
							continue;

						uint32 constraint_idx = *(constraint_island_grp.first + i);
						//auto* constraint = mPhysicsWorld->ContactConstraintCoordinator()->GetContactConstraint(*(constraint_island_grp.begin + i));

						ImGui::TableSetColumnIndex(1 + bin_grp);
						ImGui::Text("%d", constraint_idx);
					}
				}

			}


			ImGui::EndTable();
		}

		ImGui::TreePop();
	}



	/////////////////////////////////////////////////////////////////////////////////////
	/// Per Island Non Contact Constraint Binned Group (Graph Coloured)
	/////////////////////////////////////////////////////////////////////////////////////
	if (ImGui::TreeNodeEx("Per Island Non Contact Constraint Binned Group (Graph Coloured)", EditorUI::kTreeNodeFlags))
	{
		static constexpr uint32 k_total_max_bin = vx::IslandCoordinator::Splitter::kMaxBin + 1;
		if (ImGui::BeginTable("table1", k_total_max_bin + 1, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
		{
			// Display headers so we can inspect their interaction with borders
			// (Headers are not the main purpose of this section of the demo, so we are not elaborating on them now. See other sections for details)
			//if (display_headers)
			{
				ImGui::TableSetupColumn(R"(No\Bins)");
				/// bins
				for (vx::uint32 i = 0; i < k_total_max_bin; ++i)
					ImGui::TableSetupColumn((vx::StackString<6>("") << i).Data());

				ImGui::TableHeadersRow();
			}

			for (uint32 island = 0; island < mPhysicsWorld->GetIslandCoordinator()->IslandCount(); ++island)
			{
				ImGui::TableNextRow();

				ImGui::TableSetColumnIndex(0);
				ImGui::Text("Island %d", island);

				for (vx::uint32 i = 0; i < 16; ++i)
				{
					vx::Colour col = vx::Colour::RandomColour(i);

					ImGui::TableSetColumnIndex(1 + i);
					ImVec4 _col(col.R(), col.G(), col.B(), 1.0f);
					if (island > 0)
					{
						ImGui::Text("%d:", i);
						ImGui::SameLine();
					}
					ImGui::ColorButton("##", _col);
				}

				//could sort with indices 
				vx::IslandCoordinator::IslandRange<vx::uint32> constraint_island_grps[k_total_max_bin] =
				{
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr),
						vx::IslandCoordinator::IslandRange<vx::uint32>(nullptr, nullptr)
				};

				uint32 largest_bin_count = 0;
				for (uint32 i = 0; i < k_total_max_bin; ++i)
				{
					constraint_island_grps[i] = mPhysicsWorld->GetIslandCoordinator()->GetSplitter().NonContactConstraintIndicesIslandRange(island, i);
					if (constraint_island_grps[i].Valid())
						largest_bin_count = vx::Max(constraint_island_grps[i].Size(), largest_bin_count);
				}


				//vx::uint32 curr_body_count = 0;
				for (uint32 i = 0; i < largest_bin_count; ++i)
				{
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("%d", i);

					//constraint at i per bin
					for (uint32 bin_grp = 0; bin_grp < k_total_max_bin; ++bin_grp)
					{
						vx::IslandCoordinator::IslandRange<vx::uint32>& constraint_island_grp = constraint_island_grps[bin_grp];

						if (!constraint_island_grp.Valid() || i >= constraint_island_grp.Size())
							continue;

						uint32 constraint_idx = *(constraint_island_grp.first + i);
						//auto* constraint = mPhysicsWorld->ContactConstraintCoordinator()->GetContactConstraint(*(constraint_island_grp.first + i));

						ImGui::TableSetColumnIndex(1 + bin_grp);
						ImGui::Text("%d", constraint_idx);
					}
				}

			}


			ImGui::EndTable();
		}

		ImGui::TreePop();
	}



	/////////////////////////////////////////////////////////////////////////////////////
	/// Per Island Constraint Bins with Batches
	/////////////////////////////////////////////////////////////////////////////////////
	if (ImGui::TreeNodeEx(" Per Island Constraint Bins with Batches (Workload balancing)", EditorUI::kTreeNodeFlags))
	{
		ImGui::Text("Bin constraint batch size: %d", mPhysicsWorld->GetIslandCoordinator()->GetSplitter().kBatchSize);

		if (mPhysicsWorld->GetIslandCoordinator()->GetSplitter().ConstraintIndicesBuffer() == nullptr)
			ImGui::TextColored(ImVec4(1, 0, 0, 1), "Missing Debug information for island splitter constriant indices buffer; Enable flag VX_DEBUG_ISLAND_SPLITTER");
		else
		{
			for (uint32 island_idx = 0; island_idx < mPhysicsWorld->GetIslandCoordinator()->IslandCount(); ++island_idx)
			{
				///test bins 
				auto& island_split_bins = mPhysicsWorld->GetIslandCoordinator()->GetSplitter().IslandsSplitBins()[island_idx];

				uint32 total_column = 1; /// numbering column
				total_column += island_split_bins.mNumActiveBins + 1;  ///plus one non parallel bin

				vx::Colour island_col = vx::Colour::RandomColour(island_idx);
				ImGui::TextColored(ImVec4(island_col.R(), island_col.G(), island_col.B(), 1.0f), "Island %d", island_idx);
				if (ImGui::BeginTable("table1", total_column, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
				{
					using IslandSplitterBinRange = vx::IslandCoordinator::Splitter::BinConstraintsOffsetRange;
					IslandSplitterBinRange* island_splitter_bin_range = (IslandSplitterBinRange*)VX_STACK_ALLOC((island_split_bins.mNumActiveBins + 1) * sizeof(IslandSplitterBinRange));



					uint32 largest_bin_range = 0;
					uint32 total_constraint_in_island = 0;
					{
						ImGui::TableSetupColumn(R"(No\Bins)");
						/// bins
						for (vx::uint32 i = 0; i < island_split_bins.mNumActiveBins; ++i)
						{
							ImGui::TableSetupColumn((vx::StackString<6>("") << i).Data());
							//ImGui::TableSetColumnIndex(1 + i);
							//ImGui::Text("%d:", i);
							//ImGui::SameLine();
							//vx::Colour col = vx::Colour::RandomColour(i);
							//ImGui::ColorButton("##", ImVec4(col.R(), col.G(), col.B(), 1.0f));
							island_splitter_bin_range[i] = island_split_bins.mBins[i];

							largest_bin_range = vx::Max(largest_bin_range, island_splitter_bin_range[i].TotalConstraintCount());
							total_constraint_in_island += island_splitter_bin_range[i].TotalConstraintCount();
						}
						/// non parallel bin
						island_splitter_bin_range[island_split_bins.mNumActiveBins] = island_split_bins.mBins[vx::IslandCoordinator::Splitter::kMaxBin];
						largest_bin_range = vx::Max(largest_bin_range, island_splitter_bin_range[island_split_bins.mNumActiveBins].TotalConstraintCount());
						total_constraint_in_island += island_splitter_bin_range[island_split_bins.mNumActiveBins].TotalConstraintCount();


						ImGui::TableSetupColumn("Non parallel");
						//ImGui::TableSetColumnIndex(island_split_bins.mNumActiveBins);
						////ImGui::Text("Non parallel: ");
						////ImGui::SameLine();
						//vx::Colour col = vx::Colour::RandomColour(island_split_bins.mNumActiveBins);
						//ImGui::ColorButton("Non parallel: ", ImVec4(col.R(), col.G(), col.B(), 1.0f));

						ImGui::TableHeadersRow();
					}


					for (vx::uint32 i = 0; i < largest_bin_range; ++i)
					{
						ImGui::TableNextRow();

						ImGui::TableSetColumnIndex(0);
						ImGui::Text("%d", i);


						bool batch_toggle = (i / mPhysicsWorld->GetIslandCoordinator()->GetSplitter().kBatchSize) % 2 == 0;
						ImU32 col0 = IM_COL32(island_col.R8(), island_col.G8(), island_col.B8(), 100);
						ImU32 col1 = IM_COL32(50, 50, 50, 100);
						ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg0, batch_toggle ? col0 : col1);

						for (vx::uint32 bin_idx = 0; bin_idx < island_split_bins.mNumActiveBins + 1; ++bin_idx)
						{
							const auto& curr_island_splitter_bin_range = island_splitter_bin_range[bin_idx];

							if (curr_island_splitter_bin_range.TotalConstraintCount() <= i)
								continue;




							ImGui::TableSetColumnIndex(bin_idx + 1);
							bool show_constraint_offset = true;

							uint32 constraint_solver_idx = mPhysicsWorld->GetIslandCoordinator()->GetSplitter().ConstraintIndicesBuffer()[curr_island_splitter_bin_range.contactStart + i];

							if (show_constraint_offset)
							{
								ImGui::Text("%d:", curr_island_splitter_bin_range.contactStart + i);
								ImGui::SameLine();
							}
							ImGui::Text("%d", constraint_solver_idx);
						}
					}


					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("Total (%d)", total_constraint_in_island);
					for (vx::uint32 bin_idx = 0; bin_idx < island_split_bins.mNumActiveBins + 1; ++bin_idx)
					{
						ImGui::TableSetColumnIndex(bin_idx + 1);
						ImGui::Text("%d", island_splitter_bin_range[bin_idx].TotalConstraintCount());
					}


					ImGui::EndTable();
				}
			}

		}
		ImGui::TreePop();
	}



	/////////////////////////////////////////////////////////////////////////////////////
	///  Per Island Constraint Bins Solver body index
	/////////////////////////////////////////////////////////////////////////////////////
	if (ImGui::TreeNodeEx(" Per Island Constraint Bins Solver body index", EditorUI::kTreeNodeFlags))
	{
		if (mPhysicsWorld->GetIslandCoordinator()->GetSplitter().ConstraintIndicesBuffer() == nullptr)
			ImGui::TextColored(ImVec4(1, 0, 0, 1), "Missing Debug information for island splitter constriant indices buffer; Enable flag VX_DEBUG_ISLAND_SPLITTER");
		else
		{
			for (uint32 island_idx = 0; island_idx < mPhysicsWorld->GetIslandCoordinator()->IslandCount(); ++island_idx)
			{
				///test bins 
				auto& island_split_bins = mPhysicsWorld->GetIslandCoordinator()->GetSplitter().IslandsSplitBins()[island_idx];

				uint32 total_column = 1; /// numbering column
				total_column += island_split_bins.mNumActiveBins + 1;  ///plus one non parallel bin

				vx::Colour island_col = vx::Colour::RandomColour(island_idx);
				ImGui::TextColored(ImVec4(island_col.R(), island_col.G(), island_col.B(), 1.0f), "Island %d", island_idx);
				if (ImGui::BeginTable("table1", total_column, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg))
				{
					using IslandSplitterBinRange = vx::IslandCoordinator::Splitter::BinConstraintsOffsetRange;
					IslandSplitterBinRange* island_splitter_bin_range = (IslandSplitterBinRange*)VX_STACK_ALLOC((island_split_bins.mNumActiveBins + 1) * sizeof(IslandSplitterBinRange));



					uint32 largest_contact_bin_range = 0;
					uint32 largest_non_contact_bin_range = 0;

					uint32 total_constraint_in_island = 0;
					{
						ImGui::TableSetupColumn(R"(No\Bins)");
						/// bins
						for (vx::uint32 i = 0; i < island_split_bins.mNumActiveBins; ++i)
						{
							ImGui::TableSetupColumn((vx::StackString<6>("") << i).Data());
							island_splitter_bin_range[i] = island_split_bins.mBins[i];

							largest_contact_bin_range = vx::Max(largest_contact_bin_range, island_splitter_bin_range[i].NumContactConstraint());
							largest_non_contact_bin_range = vx::Max(largest_non_contact_bin_range, island_splitter_bin_range[i].NumNonContactConstraint());

							total_constraint_in_island += island_splitter_bin_range[i].TotalConstraintCount();
						}
						/// non parallel bin
						island_splitter_bin_range[island_split_bins.mNumActiveBins] = island_split_bins.mBins[vx::IslandCoordinator::Splitter::kMaxBin];
						largest_contact_bin_range = vx::Max(largest_contact_bin_range, island_splitter_bin_range[island_split_bins.mNumActiveBins].NumContactConstraint());
						largest_non_contact_bin_range = vx::Max(largest_non_contact_bin_range, island_splitter_bin_range[island_split_bins.mNumActiveBins].NumNonContactConstraint());

						total_constraint_in_island += island_splitter_bin_range[island_split_bins.mNumActiveBins].TotalConstraintCount();


						ImGui::TableSetupColumn("Non parallel");

						ImGui::TableHeadersRow();
					}


					for (vx::uint32 i = 0; i < largest_contact_bin_range; ++i)
					{
						ImGui::TableNextRow();

						ImGui::TableSetColumnIndex(0);
						ImGui::Text("%d", i);

						for (vx::uint32 bin_idx = 0; bin_idx < island_split_bins.mNumActiveBins + 1; ++bin_idx)
						{
							const auto& curr_island_splitter_bin_range = island_splitter_bin_range[bin_idx];

							if (curr_island_splitter_bin_range.NumContactConstraint() <= i)
								continue;


							ImGui::TableSetColumnIndex(bin_idx + 1);

							uint32 constraint_solver_idx = mPhysicsWorld->GetIslandCoordinator()->GetSplitter().ConstraintIndicesBuffer()[curr_island_splitter_bin_range.contactStart + i];
							const auto* contact_corrd = mPhysicsWorld->ContactConstraintCoordinator()->GetContactConstraint(constraint_solver_idx);

							ImGui::Text("%d; %d", contact_corrd->BodyA().Value(), contact_corrd->BodyB().Value());
						}
					}

					ImGui::TableNextRow();
					ImGui::TableNextRow();


					if (!mPhysicsWorld->GetConstraintSolver()->GetLinearRowPtr())
						ImGui::TextColored(ImVec4(1, 0, 0, 1), "Missing persistent buffer information for constraint solver linera row");
					else
					{
						for (vx::uint32 i = 0; i < largest_non_contact_bin_range; ++i)
						{
							ImGui::TableNextRow();

							ImGui::TableSetColumnIndex(0);
							ImGui::Text("%d", i);

							for (vx::uint32 bin_idx = 0; bin_idx < island_split_bins.mNumActiveBins + 1; ++bin_idx)
							{
								const auto& curr_island_splitter_bin_range = island_splitter_bin_range[bin_idx];

								if (curr_island_splitter_bin_range.NumNonContactConstraint() <= i)
									continue;


								ImGui::TableSetColumnIndex(bin_idx + 1);

								uint32 constraint_solver_idx = mPhysicsWorld->GetIslandCoordinator()->GetSplitter().ConstraintIndicesBuffer()[curr_island_splitter_bin_range.nonContactStart + i];

								const auto* contact_corrd = mPhysicsWorld->GetConstraintSolver()->GetLinearRowPtr() + constraint_solver_idx;

								ImGui::Text("%d; %d", contact_corrd->bodyAidx.Value(), contact_corrd->bodyBidx.Value());
							}
						}
					}


					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("Total (%d)", total_constraint_in_island);
					for (vx::uint32 bin_idx = 0; bin_idx < island_split_bins.mNumActiveBins + 1; ++bin_idx)
					{
						ImGui::TableSetColumnIndex(bin_idx + 1);
						ImGui::Text("%d", island_splitter_bin_range[bin_idx].TotalConstraintCount());
					}


					ImGui::EndTable();
				}
			}

		}
		ImGui::TreePop();
	}

}

void Application::SolverBodyPhysicsBodyWindow()
{
	if (ImGui::Begin("SolverBodyPhysicsBodyWindow", &mPhysicsUIPanels.showSolverBodyPhysicsBodyWindow))
	{
		for (uint32 sb_idx = 0; sb_idx < mPhysicsWorld->GetConstraintSolver()->GetBodiesCount(); ++sb_idx)
		{
			const auto& sb = mPhysicsWorld->GetConstraintSolver()->GetBodiesPtr()[sb_idx];
			ImGui::Text("%d: %d", sb_idx, sb.bodyID.ID());
		}
	}
	ImGui::End();
}

void Application::CreateConstraintsWindow()
{
	if (ImGui::Begin("Create Constraints Window", &mPhysicsUIPanels.createConstraints))
	{
		ImGui::Text("Using mouse hover to capture bodies");
		
		if (mCurrScenario && mCurrScenario->mMouseHoveringBody.IsValid())
		{
			ImGui::Text("Current Hovered Body: %d", mCurrScenario->mMouseHoveringBody.ID());

			bool ctr_pressed = Input::GetKey(InputKeyCode::RightControl) || Input::GetKey(InputKeyCode::LeftControl);
			if (ctr_pressed && Input::GetKey(InputKeyCode::A))
			{
				if (mAppCreateConstraint.body_b != mCurrScenario->mMouseHoveringBody)
					mAppCreateConstraint.body_a = mCurrScenario->mMouseHoveringBody;
				else
					VX_LOG_WARN("Cant assign same body to two constraints");
			}
			if (ctr_pressed && Input::GetKey(InputKeyCode::B))
			{
				if (mAppCreateConstraint.body_a != mCurrScenario->mMouseHoveringBody)
					mAppCreateConstraint.body_b = mCurrScenario->mMouseHoveringBody;
				else
					VX_LOG_WARN("Cant assign same body to two constraints");
			}
		}
	
		ImGui::Text("Ctrl + A: for body A");
		ImGui::Text("Ctrl + B: for body B");
		if (ImGui::Button((mPhysicsAppSetting.StateStats().paused) ? "Paused (Play)" : "Running (Pause)"))
			mPhysicsAppSetting.StateStats().paused = !mPhysicsAppSetting.StateStats().paused;
		ImGui::Separator();

		ImGui::Text("Body A: %d", mAppCreateConstraint.body_a.ID());
		ImGui::SameLine();
		if (ImGui::Button("Reset"))
			mAppCreateConstraint.body_a = vx::BodyID();
		ImGui::Text("Body B: %d", mAppCreateConstraint.body_b.ID());
		ImGui::SameLine();
		ImGui::PushID(&mAppCreateConstraint.body_b);
		if (ImGui::Button("Reset"))
			mAppCreateConstraint.body_b = vx::BodyID();
		ImGui::PopID();

		ImGui::DragFloat3("Anchor A", &mAppCreateConstraint.anchor_a[0], 0.01f);
		ImGui::SameLine();ImGui::ColorEdit3("##DebugColA", &mAppCreateConstraint.anchorADebugCol[0], ImGuiColorEditFlags_NoInputs);
		ImGui::DragFloat3("Anchor B", &mAppCreateConstraint.anchor_b[0], 0.01f);
		ImGui::SameLine();ImGui::ColorEdit3("##DebugColB", &mAppCreateConstraint.anchorBDebugCol[0], ImGuiColorEditFlags_NoInputs);


		constexpr const char* sp_type_names[] = { "Distance Constraint", "Point Constraint" };
		int curr_sp_type = static_cast<int>(mAppCreateConstraint.type);
		VX_ASSERT(curr_sp_type < 2);
		if (ImGui::Combo("Type", &curr_sp_type, sp_type_names, IM_ARRAYSIZE(sp_type_names)))
		{
			mAppCreateConstraint.type = static_cast<vx::ConstraintType>(curr_sp_type);

			if (mAppCreateConstraint.type == vx::ConstraintType::Distance)
				mAppCreateConstraint.SwitchDefaultDistance();
			else if (mAppCreateConstraint.type == vx::ConstraintType::Point)
				mAppCreateConstraint.SwitchDefaultPoint();
		}

		if(mAppCreateConstraint.type == vx::ConstraintType::Distance)
		{
			ImGui::DragFloat("Min Distance", &mAppCreateConstraint.min_dist, 0.1f);
			ImGui::DragFloat("Max Distance", &mAppCreateConstraint.max_dist, 0.1f);

			ImGui::SeparatorText("Spring Setting");

			ImGui::SliderAngle("mFrequency [Hz:Rad/sec]", &mAppCreateConstraint.freq, 0.0f);

			ImGui::DragFloat("Damping Ratio", &mAppCreateConstraint.damping, 0.01f);
		}
		else if (mAppCreateConstraint.type == vx::ConstraintType::Point)
		{
			ImGui::Checkbox("Enable Velocity Bias", &mAppCreateConstraint.enableVelocityBias);
			ImGui::DragFloat("Error Threshold", &mAppCreateConstraint.errorTreshold, 0.01f);
		}

		if (ImGui::Button("Create Constraint"))
		{
			mCurrScenario->CreateConstraint(mAppCreateConstraint, nullptr);
			
			//mAppCreateConstraint = AppCreateConstraint();
			//omly reset bodies
			mAppCreateConstraint.body_a = vx::BodyID();
			mAppCreateConstraint.body_b = vx::BodyID();
		}

		ImGui::SeparatorText("Inspect");
		ImGui::Checkbox("Debug Line", &mAppCreateConstraint.debugLine);
		ImGui::SliderFloat("Debug Sphere", &mAppCreateConstraint.sphereSize, 0.01f, 1.0f);
		ImGui::Checkbox("Highlight Bodies", &mAppCreateConstraint.highlightBodies);
	}
	ImGui::End();
}


