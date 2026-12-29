// Part of Vortrix Physics Engine
// SPDX-FileCopyrightText: 2025 Jagunmolu (Conqster)
// SPDX-License-Identifier: MIT

#include "EditorUI.h"

#include "VxGLPlatform.h"

#if defined(_MSC_VER) && defined(__clang__)
VX_CLANG_SUPPRESS_WARNING_PUSH("-Wnontrivial-memcall")
#endif //defined(_MSC_VER) && defined(__clang__)

#include <External/imgui/imgui.h>
#include <External/imgui/imgui_impl_glfw.h>
#include <External/imgui/imgui_impl_opengl3.h>

#if defined(_MSC_VER) && defined(__clang__)
VX_CLANG_SUPPRESS_WARNING_POP
#endif ///defined(_MSC_VER) && defined(__clang__)

#include <SampleFramework/SampleFramework.h>
#include "Vortrix/Particles/Particle.h"
#include "Vortrix/Dynamics/Body/Body.h"

#include "Vortrix/Collision/Shapes/Shape.h"

#include "SampleFramework/Renderer/Texture.h"

#include "Vortrix/Dynamics/Body/BodyManager.h"
#include "Vortrix/PhysicsWorld.h"

#include "Vortrix/Dynamics/Constraints/DistanceConstraint.h"
#include "Vortrix/Dynamics/Constraints/PointConstraint.h"
//
//template<typename Enum>
//extern bool UICombo(const char* label, Enum& value, const char* items_separated_by_zeros, int height_in_items = -1)
//{
//
//}

vx::Colour EditorUI::kAccent = vx::Colour(0.3f, 0.75f, 0.8f, 1.0f);
vx::Colour EditorUI::kSecondaryAccent = vx::Colour(.102f, .42f, .478f, 1.0f);
ImGuiTreeNodeFlags EditorUI::kTreeNodeFlags = ImGuiTreeNodeFlags_Framed;


EditorUI::ScopePushItemWidth::ScopePushItemWidth(float width)
{
	ImGui::PushItemWidth(width);
}

EditorUI::ScopePushItemWidth::~ScopePushItemWidth()
{
	ImGui::PopItemWidth();
}


bool EditorUI::SliderInt(const char* label, int* v, int v_min, int v_max, const char* format, ImGuiSliderFlags flags)
{
	ScopePushItemWidth size(kSliderWidth);
	return ImGui::SliderScalar(label, ImGuiDataType_S32, v, &v_min, &v_max, format, flags);
}

bool EditorUI::SliderFloat(const char* label, float* v, float v_min, float v_max, const char* format, ImGuiSliderFlags flags)
{
	ScopePushItemWidth size(kSliderWidth);
	return ImGui::SliderScalar(label, ImGuiDataType_Float, v, &v_min, &v_max, format, flags);
}

bool EditorUI::DragFloat(const char* label, float* v, float v_speed, float v_min, float v_max, const char* format, ImGuiSliderFlags flags)
{
	ScopePushItemWidth size(kSliderWidth);
	return ImGui::DragScalar(label, ImGuiDataType_Float, v, v_speed, &v_min, &v_max, format, flags);
}

bool EditorUI::DragInt(const char* label, int* v, float v_speed, int v_min, int v_max, const char* format, ImGuiSliderFlags flags)
{
	ScopePushItemWidth size(kSliderWidth);
	return ImGui::DragScalar(label, ImGuiDataType_S32, v, v_speed, &v_min, &v_max, format, flags);
}

void EditorUI::TextColoured(const Colour col, const char* fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	vx::Vec4 c = col;
	ImGui::TextColoredV(ImVec4(c[0], c[1], c[2], c[3]), fmt, args);
	va_end(args);
}

void EditorUI::TextColourWrapped(const vx::Colour col, const char* fmt, ...)
{
	va_list args;
	va_start(args, fmt);
	ImGui::PushStyleColor(ImGuiCol_Text, col);
	ImGui::TextWrappedV(fmt, args);
	ImGui::PopStyleColor();
	va_end(args);
}

void EditorUI::ResolvePanelPosSize(float target_width, float target_height, vx::Vec2& o_pos, vx::Vec2& o_size, 
	PanelScreenAnchor screen_anchor, vx::Vec2 max_ratio_screen)
{
	VX_VARIABLE_PROFILE_FUNCTION();
	VX_ASSERT(!mFrameWorkableScreenSize.IsZero());

	float frame_screen_width = mFrameWorkableScreenSize[0];
	float frame_screen_height = mFrameWorkableScreenSize[1];


	vx::Vec2 workable_pos_origin = vx::Vec2(0.0f, mFrameMenuItemY);//menu item y size 25
	vx::Vec2 workable_win_size = vx::Vec2(frame_screen_width, frame_screen_height - mFrameMenuItemY);//menu item y size 25

	//top left 
	float screen_padding = 5.0f;

	///test remove side paddingd 
	workable_win_size -= vx::Vec2(2 * screen_padding);

	max_ratio_screen = vx::Vec2::Clamp(max_ratio_screen, vx::Vec2::Zero(), vx::Vec2::One());

	float panel_width = vx::Min(target_width, workable_win_size[0] * max_ratio_screen[0]);

	float panel_height = vx::Min(target_height, workable_win_size[1] * max_ratio_screen[1]);

	vx::Vec2 panel_size(panel_width, panel_height);;




	vx::Vec2 pos_offset;
	/// top right consider primary simulation panel
	/// use the approraite corrd 
	/// for this instamce top right 
	///// then consider the appropriate panel 
	//vx::Vec2 target_panel_pos(1550.0f, 35.0f);//its top left
	//pos_offset[0] -= vx::Abs(target_panel_pos[0] - frame_screen_width);

	const bool consider_target_panel = false;

	///for now, target panel is to the right (primary panel)
	if (consider_target_panel)
	{
		frame_screen_width = vx::Min(mFramePrimaryPanelPos[0], frame_screen_width);

	}

	switch (screen_anchor)
	{
	case PanelScreenAnchor::TopLeft:
		pos_offset = vx::Vec2(screen_padding);
		break;
	case PanelScreenAnchor::BottomLeft:
	{
		const float disp_alongY = (frame_screen_height - mFrameMenuItemY) +// move point downward along Y & consider the menu height size
			-(screen_padding + panel_size[1]);///take into account the bottom padding and panel size
		pos_offset = vx::Vec2(screen_padding, disp_alongY);
	}
	break;
	case PanelScreenAnchor::HackTopRightConsiderPrimaryPanel:
		frame_screen_width = vx::Min(mFramePrimaryPanelPos[0], frame_screen_width);

	case PanelScreenAnchor::TopRight:
	{
		float disp_alongX = (frame_screen_width)+ // move point downward along X
			-(screen_padding + panel_size[0]);///take into account the bottom padding and panel size
		pos_offset = vx::Vec2(disp_alongX, screen_padding);
	}
	break;
	case PanelScreenAnchor::BottomRight:
	{
		vx::Vec2 disp = vx::Vec2(frame_screen_width, frame_screen_height - mFrameMenuItemY) - (vx::Vec2(screen_padding) + panel_size);
		pos_offset = disp;
	}
		break;
	case PanelScreenAnchor::Center:
	{
		vx::Vec2 win_center = vx::Vec2(frame_screen_width, frame_screen_height) * 0.5f;
		//vx::Vec2 disp = vx::Vec2(frame_screen_width, frame_screen_height - mFrameMenuItemY) - (vx::Vec2(screen_padding) + panel_size);
		vx::Vec2 disp = win_center - (vx::Vec2(screen_padding) + panel_size * 0.5f);
		pos_offset = disp;
	}
		break;
	}

	vx::Vec2 panel_pos = workable_pos_origin + pos_offset;

	o_pos = panel_pos;
	o_size = panel_size;
}

bool EditorUI::BeginPanel(const char* name, bool* p_open, ImGuiWindowFlags flags)
{
	return ImGui::Begin(name, p_open, flags);
}

bool EditorUI::BeginPanel_Cond(const char* name, bool* p_open, float target_width, float target_height,
	PanelScreenAnchor screen_anchor, vx::Vec2 max_ratio_screen, ImGuiWindowFlags flags, ImGuiCond cond)
{
	vx::Vec2 pos;
	vx::Vec2 size;
	ResolvePanelPosSize(target_width, target_height, pos, size, screen_anchor, max_ratio_screen);
	ImGui::SetNextWindowPos(ImVec2(pos[0], pos[1]), cond);
	ImGui::SetNextWindowSize(ImVec2(size[0], size[1]), cond);

	return ImGui::Begin(name, p_open, flags);
}

void EditorUI::EndPrimaryPanel()
{
	VX_ASSERT(mBeginPrimaryPanel);

	mBeginPrimaryPanel = false;
	ImVec2 pos = ImGui::GetWindowPos();
	mFramePrimaryPanelPos.SetXY(pos.x, pos.y);
	ImVec2 size = ImGui::GetWindowSize();
	mFramePrimaryPanelSize.SetXY(size.x, size.y);

	ImGui::End();
}

bool EditorUI::BeginPanel(const char* name, bool* p_open, float target_width, float target_height,
	PanelScreenAnchor screen_anchor, vx::Vec2 max_ratio_screen, ImGuiWindowFlags flags)
{
	return BeginPanel_Cond(name, p_open, target_width, target_height, screen_anchor, max_ratio_screen, flags, ImGuiCond_Appearing);
}

void EditorUI::EndPanel()
{
	ImGui::End();
}

bool EditorUI::BeginPrimaryPanel(const char* name, bool* p_open, float target_width, float target_height,
	PanelScreenAnchor screen_anchor, vx::Vec2 max_ratio_screen, ImGuiWindowFlags flags)
{
	VX_ASSERT(!mBeginPrimaryPanel);
	mBeginPrimaryPanel = true;
	return BeginPanel_Cond(name, p_open, target_width, target_height, screen_anchor, max_ratio_screen, flags, ImGuiCond_Always);
}



void EditorUI::Initialise(GLFWwindow* glfw_win)
{
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;


	//ImGui Renderer
	ImGui_ImplGlfw_InitForOpenGL(glfw_win, true);
	ImGui_ImplOpenGL3_Init("#version 400");

	float x_scale, y_scale;
	glfwGetWindowContentScale(glfw_win, &x_scale, &y_scale);

	
	///TO-DO: update the font an ui scale, when swicthing windo between monitors with different DPIs 
	io.Fonts->AddFontFromFileTTF("Assets/fonts/Inter_18pt-Regular.ttf", std::roundf(15.0f * x_scale));

	ImGuiStyle* style = &ImGui::GetStyle();
	if (x_scale != 0.0f)
		style->ScaleAllSizes(x_scale);


	style->WindowRounding = 4.0f;
	style->FrameRounding = 5.0f;
	style->GrabRounding = 6.0f;

	////Style 
	style->WindowPadding = ImVec2(10.0f, 10.0f);
	style->FramePadding = ImVec2(8.0f, 4.0f);
	style->CellPadding = ImVec2(6.0f, 4.0f);
	style->ItemSpacing = ImVec2(8.0f, 7.0f);
	style->ItemInnerSpacing = ImVec2(7.0f, 4.0f);
	style->IndentSpacing = 18.0f;
	style->ScrollbarSize = 12.0f;
	style->GrabMinSize = 10.0f;

	style->WindowBorderSize = 1.0f;
	style->FrameBorderSize = 0.0f;
	style->PopupBorderSize = 1.0f;
	style->TabBorderSize = 0.0f;
	style->SeparatorTextBorderSize = 1.0f;

	style->WindowRounding = 4.0f;
	style->ChildRounding = 4.0f;
	style->PopupRounding = 4.0f;
	style->FrameRounding = 3.0f;
	style->GrabRounding = 3.0f;
	style->ScrollbarRounding = 3.0f;
	style->TabRounding = 3.0f;

	style->WindowTitleAlign = ImVec2(0.0f, 0.5f);




	///COLOUR SCHEME
	ImVec4* colours = style->Colors;

	colours[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.11f, 0.141f, 0.95f);

	colours[ImGuiCol_Border] = ImVec4(0.0f, 0.0f, 0.0f, 0.55f);

	colours[ImGuiCol_FrameBg] = ImVec4(0.140f, 0.140f, 0.19f, 1.000f);
	colours[ImGuiCol_FrameBgHovered] = ImVec4(.2f, 0.2f, 0.24f, 1.000f);
	colours[ImGuiCol_FrameBgActive] = ImVec4(.2f, 0.28f, 0.38f, 1.0f);

	colours[ImGuiCol_CheckMark] = ImVec4(0.3f, 0.75f, 0.8f, 1.0f);

	colours[ImGuiCol_Button] = ImVec4(0.22f, 0.23f, 0.30f, 1.0f);
	colours[ImGuiCol_ButtonHovered] = ImVec4(0.28f, 0.3f, 0.34f, 1.0f);
	colours[ImGuiCol_ButtonActive] = ImVec4(0.0f, 0.302f, 0.349f, 0.4f);


	//colours[ImGuiCol_Header] = ImVec4(0.0, 0.3, 0.35, 0.4);
	colours[ImGuiCol_Header] = ImVec4(0.24f, 0.25f, 0.35f, 0.4f);
	colours[ImGuiCol_HeaderHovered] = ImVec4(.3f, .32f, .45f, .8f);
	colours[ImGuiCol_HeaderActive] = ImVec4(.28f, .38f, .52f, 1.0f);


	//colours[ImGuiCol_Tab] = ImVec4(0.0, 0.302, 0.349, 0.4);
	colours[ImGuiCol_Tab] = ImVec4(0.16f, .17f, .2f, 1.f);
	//colours[ImGuiCol_TabHovered] = ImVec4(0.251, 0.702, 0.702, 1.0);
	colours[ImGuiCol_TabHovered] = ImVec4(.24f, .26f, .3f, 1.0f);
	//colours[ImGuiCol_TabActive] = ImVec4(0.1, .42, 0.48, 1.0);
	colours[ImGuiCol_TabActive] = ImVec4(.102f, .42f, .478f, 1.0f);


	colours[ImGuiCol_SeparatorHovered] = ImVec4(0.25f, 0.48f, 0.62f, 0.78f);
	colours[ImGuiCol_SeparatorActive] = ImVec4(0.25f, 0.48f, 0.62f, 1.0f);

	colours[ImGuiCol_ResizeGrip] = ImVec4(0.25f, 0.48f, 0.62f, 0.2f);
	colours[ImGuiCol_ResizeGripHovered] = ImVec4(0.25f, 0.48f, 0.62f, 0.67f);
	colours[ImGuiCol_ResizeGripActive] = ImVec4(0.25f, 0.48f, 0.62f, 0.95f);

	colours[ImGuiCol_SliderGrab] = ImVec4(.102f, .42f, .478f, 1.0f);
	colours[ImGuiCol_SliderGrabActive] = ImVec4(0.302f, .749f, 0.8f, 1.0f);

	colours[ImGuiCol_TitleBg] = ImVec4(0.11f, 0.11f, 0.141f, 0.95f);
	colours[ImGuiCol_TitleBgActive] = ImVec4(0.12f, 0.16f, 0.20f, 0.95f);
	colours[ImGuiCol_TitleBgCollapsed] = ImVec4(0.11f, 0.11f, 0.141f, 0.95f);

	colours[ImGuiCol_NavHighlight] = ImVec4(0.3f, 0.75f, 0.8f, 1.0f);

	
}


void EditorUI::BeginNewFrame(float screen_width, float screen_height)
{
	mFrameWorkableScreenSize.SetXY(screen_width, screen_height);
	mBeginPrimaryPanel = false;
	mFramePrimaryPanelSize.SetXY(0.0f, 0.0f);

	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplGlfw_NewFrame();
	
	
	ImGui::NewFrame();
}

void EditorUI::RenderFrame()
{
	VX_VARIABLE_PROFILE_FUNCTION();
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void EditorUI::Shutdown()
{
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplGlfw_Shutdown();
	ImGui::DestroyContext();
}

bool EditorUI::UIBlockingMouseInput() const
{
	ImGuiIO& io = ImGui::GetIO();
	return io.WantCaptureMouse;
}

bool EditorUI::UIBlockingKeyboardInput() const
{
	ImGuiIO& io = ImGui::GetIO();
	return io.WantCaptureKeyboard;
}

bool EditorUI::UIBlockingCharTextInput() const
{
	ImGuiIO& io = ImGui::GetIO();
	return io.WantTextInput;
}

bool EditorUI::UIBlockingInput() const
{
	ImGuiIO& io = ImGui::GetIO();
	return io.WantCaptureMouse || io.WantCaptureKeyboard;
}

bool EditorUI::BeginMainMenu() const
{
	return ImGui::BeginMainMenuBar();
}

void EditorUI::EndMainMenu()
{
	ImGui::EndMainMenuBar();
	ImVec2 size = ImGui::GetItemRectSize();
	mFrameMenuItemY = size.y;
}

void EditorUI::DrawParticlesOverlayItems(std::vector<vx::Particles::Particle>& particles) const
{
	auto draw_particle_prop = [](vx::Particles::Particle& particle) {
		ImGui::DragFloat3("mPosition: ", &particle.mPosition[0], 0.1f);
		ImGui::SliderFloat("mDamping", &particle.mDamping, 0.0f, 1.0f);
		ImGui::SliderFloat("mMass", &particle.mMass, 0.0f, 200.0f, "%.1f");
		ImGui::SliderFloat("mRadius", &particle.mRadius, 0.0f, 1.0f);
		if (ImGui::TreeNode("Properties state"))
		{
			ImGui::Text("mAcceleration: %s", particle.mAcceleration.ToString().c_str());
			ImGui::Text("mAccumulatedForce: %s", particle.mAccumlatedForce.ToString().c_str());
			ImGui::Text("mVelocity: %s", particle.mVelocity.ToString().c_str());
			ImGui::TreePop();
		}
	};

	uint32 count = static_cast<uint32>(particles.size());
	for (size_t i = 0; i < count; ++i)
	{
		auto& p = particles[i];
		ImGui::PushID(&p);
		ImGui::SeparatorText(("Particle " + std::to_string(i)).c_str());
		draw_particle_prop(p);
		ImGui::PopID();
	}
}


/// bodyEulerAngle
	/// not using vec3 as its vector 4 underthehood
	/// hence 16 bytes where 4 bytes is waste 
	/// the 4 bytes could be used for flags etc
struct BodyEulerAngle
{
	//VX_CLANG_SUPPRESS_WARNING_PUSH("-Wgnu-anonymous-struct")
	//VX_CLANG_SUPPRESS_WARNING("-Wnested-anon-types")
	VX_SUPPRESS_WARNINGS_PUSH
	union
	{
		struct { float pitch, yaw, roll; };
		float angles[3];
	};
	VX_SUPPRESS_WARNING_POP

	bool localSpace = true;
	bool bDirty = false;

	vx::Vec3 ToVec3()
	{
		return vx::Vec3(pitch, yaw, roll);
	}

	void FromVec3(const vx::Vec3& vec)
	{
		pitch = vec.X();
		yaw = vec.Y();
		roll = vec.Z();
	}

	//for ui 
	float& operator[](uint32_t i)
	{
		VX_ASSERT(i < 3, "out of bounds");
		return angles[i];
	}
	float const& operator[](uint32_t i) const
	{
		VX_ASSERT(i < 3, "out of bounds");
		return angles[i];
	}

};
template<vx::EMotionType Type>
void EditorUI::DrawBodyOverlayDetailsImpl(vx::Body& body, vx::BodyManager* body_manager)
//void EditorUI::DrawBodyOverlayDetailsImpl(vx::Body& body, vx::BodyDebug& body_debug_info)
{
	static std::vector<BodyEulerAngle> cache_body_euler;

	if (body.ID().Idx() >= cache_body_euler.size())
	{
		cache_body_euler.resize(body.ID().Idx() + 1);
		vx::Vec3 angle = vx::RadToDeg(body.Orientation().GetEulerAngles());
		cache_body_euler[body.ID().Idx()].FromVec3(angle);
	}

	auto& euler = cache_body_euler[body.ID().Idx()];

	Vec3 p = body.Position();
	TextColoured(kAccent, "Island Idx/Active Idx/Awake: %d / %d / %s", body.GetIslandIndex(), body.GetIndexInActiveBodies(), (body.mAwake) ? "true" : "false");
	TextColoured(kAccent, "Body Type/Shape: %s / %s", vx::MotionTypeNames(body.GetMotionType()), body.GetShape()->ShapeTypeName());
	//ImGui::Text("Awake: %s", (body.mAwake) ? "true" : "false");

	bool needs_activation = false;

	ImGui::Separator();
	if (ImGui::DragFloat3("Position ", &p[0], 0.01f))
	{
		///world -space
		if (!euler.localSpace)
			body.SetPosition(p);
		else
		{
			vx::Vec3 old_pos = body.Position();
			vx::Vec3 delta = p - old_pos;
			delta = body.Orientation().InverseRotate(delta);
			body.SetPosition(old_pos + delta);
			//ImGui::TextColored(ImVec4(1, 0, 0, 1), "This causes position ui output missmatch in Local space");
		}
		if(body.IsDynamic() && !body.IsAwake()) needs_activation = true;
	}

	if (body.IsAwake())
	{
		vx::Vec3 angle = vx::RadToDeg(body.Orientation().GetEulerAngles());
		euler.FromVec3(angle);
	}

	BodyEulerAngle old_angle = euler;
	bool change = ImGui::DragFloat3("Euler", &euler[0], 0.25f);
	if (change)
	{
		vx::Vec3 angle_dt = euler.ToVec3() - old_angle.ToVec3();

		for (uint32_t i = 0; i < 3; ++i)
			angle_dt[i] = fmod(angle_dt[i] + 180.0f, 360.0f) - 180.0f;

		vx::Quat dq = vx::Quat::FromEulerAngle(vx::DegToRad(angle_dt));

		//local - space 
		if (euler.localSpace)
			body.SetOrientation((body.Orientation() * dq).Normalised());
		//world - space 
		else
			body.SetOrientation((dq * body.Orientation()).Normalised());

		if(body.IsDynamic() && !body.IsAwake()) needs_activation = true;
	}
	ImGui::Checkbox("Local Space", &euler.localSpace);
	ImGui::Separator();

	if constexpr (Type == EMotionType::Dynamic)
	{
		EditorUI::SliderFloat("Linear Damping", &body.mLinearDamping, 0.0f, 1.0f);
		EditorUI::SliderFloat("Angular Damping", &body.mAngularDamping, 0.0f, 1.0f);
	}

	EditorUI::SliderFloat("Friction Coefficent", &body.mFriction, 0.0f, 1.0f);
	EditorUI::SliderFloat("Restitution Coefficent", &body.mRestitution, 0.0f, 1.0f);

	if constexpr (Type == EMotionType::Dynamic)
	{
		if (ImGui::Button("Clear Forces", ImVec2(100, 0)))
			body.ClearAccumulatedForces();
		ImGui::SameLine();
		if (ImGui::Button("Clear Velocities", ImVec2(120, 0)))
			body.ClearVelocities();
		if (ImGui::Button("Wakeup"))
			needs_activation = true;

		if (ImGui::TreeNodeEx("Max Speed", kTreeNodeFlags))
		{
			EditorUI::DragFloat("Squared Linear", &body.mMaxLinearVelocity);
			EditorUI::DragFloat("Squared Angular", &body.mMaxAngularVelocity);
			ImGui::TreePop();
		}
		DynamicsDofs _dof = body.GetAllowedDynamicsDof();
		DrawAllowedDofFlags(_dof);
		body.SetAllowedDynamicsDof(_dof);
	}

	vx::BodyDebug& body_debug_info = body_manager->GetBodyDebugInfo(body);
	//ImGui::SliderFloat("mMass", &body.mMass, 0.0f, 200.0f, "%.1f");
	//ImGui::SliderFloat("mRadius", &body.mRadius, 0.0f, 1.0f);
	if (ImGui::TreeNodeEx("Step phase", kTreeNodeFlags))
	{
		EditorUI::DrawBodyFlags(body_debug_info.simulationStats.phase);
		ImGui::TreePop();
	}
	if (ImGui::TreeNodeEx("Properties state", kTreeNodeFlags))
	{
		//ImGui::Text("Acceleration: %s", body.mAcceleration.ToString().c_str());
		vx::Vec3 body_orientation_euler = body.Orientation().GetEulerAngles();
		ImGui::SeparatorText("Transformation");
		ImGui::Text("Euler Angles: %s degrees", vx::RadToDeg(body_orientation_euler).ToString().c_str());
		ImGui::Text("UI Cache Euler Angles: %s degrees", euler.ToVec3().ToString().c_str());
		ImGui::Text("Orientation Quat: %s ", body.Orientation().ToString().c_str());

		ImGui::SeparatorText("Motion Dynamics");
		ImGui::Text("Linear Velocity: %s", body.mLinearVelocity.ToString().c_str());
		ImGui::Text("Linear Speed: %s m/s", std::to_string(body.mLinearVelocity.Length()).c_str());
		ImGui::Text("Angular Velocity: %s", body.mAngularVelocity.ToString().c_str());
		ImGui::Text("Angular Speed: %s rad/s", std::to_string(body.mAngularVelocity.Length()).c_str());
		ImGui::Text("Force Accumulated: %s", body.mForceAccumulated.ToString().c_str());
		ImGui::Text("Torque Accumulated: %s", body.mTorqueAccumulated.ToString().c_str());
		ImGui::Text("Sleep Timer: %f", body.mSleepTimer);
		auto& body_stat = body_debug_info.simulationStats;
		ImGui::Text("Max Attained Linear Speed Squared: %f(m/s)^2", body_stat.maxAttainedLinearVelocitySq);
		ImGui::Text("Max Angular Speed Squared: %f(rad/s)^2", body_stat.maxAttainedAngularVelocitySq);

		ImGui::SeparatorText("Mass Properties");
		ImGui::Text("Mass: %f kg.", body.Mass());
		ImGui::Text("Diagonal Inverse Inertia: %s", body.GetLocalInvInertiaDiagonal().ToString().c_str());
		ImGui::TreePop();
	}
	if (ImGui::TreeNodeEx("Debug Shape Properies", kTreeNodeFlags))
	{
		auto shape = body.GetShape();
		ImGui::Text("Type: %s", shape->ShapeTypeName());
		ImGui::Text("Density: %f", shape->Density());
		switch (shape->Type())
		{
		case ShapeType::Sphere: ImGui::Text("Radius %f", shape->HalfExtents().X());
			break;
		case ShapeType::Box:
		case ShapeType::Capsule:
		case ShapeType::Plane:
			ImGui::Text("Half Size %s", shape->HalfExtents().ToString().c_str());
			break;
		default:
			break;
		}

		MassProperties mp = shape->GetMassProperties();
		ImGui::Text("Mass: %f", mp.mass);
		ImGui::Text("Inertia Tensor: %s", mp.inertialTensorDiagonal.ToString().c_str());
		if constexpr (Type == vx::EMotionType::Dynamic)
			ImGui::Text("Inv Inertia Tensor: %s", (Vec3::LoadFloat3Raw(mp.inertialTensorDiagonal)).Reciprocal().ToString().c_str());

		ImGui::TreePop();
	}

	if (needs_activation)
	{
		const vx::BodyID body_id = body.ID();
		body_manager->ActivateBodies(&body_id, 1);
	}
}

void EditorUI::DrawBodyOverlayDetails(vx::BodyID& body_id, vx::PhysicsWorld* physics_world)
{
	//using Draw_Body_Detail_Func = void(EditorUI::*)(vx::Body&, vx::BodyDebug&);
	using Draw_Body_Detail_Func = void(EditorUI::*)(vx::Body&, vx::BodyManager*);
	static const Draw_Body_Detail_Func draw_body_table[3] =
	{
		&EditorUI::DrawBodyOverlayDetailsImpl<EMotionType::Static>,
		nullptr, //kinematic
		&EditorUI::DrawBodyOverlayDetailsImpl<EMotionType::Dynamic>
	};

	VX_ASSERT(body_id.IsValid());


	auto& body = physics_world->GetBodyManager().GetBody(body_id);
	(this->*draw_body_table[static_cast<int>(body.GetMotionType())])(
		body, &physics_world->GetBodyManager());
		//body, physics_world->GetBodyManager().GetBodyDebugInfo(body_id));

	if (ImGui::Button("Delete"))
	{
		physics_world->RemoveBody(body_id);
		body_id = BodyID();
	}
}

void EditorUI::DrawBodiesOverlayItems(vx::BodyManager& body_manager, vx::PhysicsWorld* physics_world)
{
	std::vector<vx::Body>& bodies = body_manager.GetBodies();

	//funcion map 
	//using Draw_Body_Detail_Func = void(EditorUI::*)(vx::Body&, vx::BodyDebug&);
	using Draw_Body_Detail_Func = void(EditorUI::*)(vx::Body&, vx::BodyManager*);
	static const Draw_Body_Detail_Func draw_body_table[3] =
	{
		&EditorUI::DrawBodyOverlayDetailsImpl<EMotionType::Static>,
		nullptr, //kinematic
		&EditorUI::DrawBodyOverlayDetailsImpl<EMotionType::Dynamic>
	};

	uint32 count = static_cast<uint32>(bodies.size());
	for (size_t i = 0; i < count; ++i)
	{
		auto& p = bodies[i];

		vx::BodyID id = p.ID();
		if (!id.IsValid())
			continue;

		ImGui::PushID(&p);
		ImGui::SeparatorText(body_manager.GetBodyDebugName(id));
		//draw_body_prop(p);
		(this->*draw_body_table[static_cast<int>(p.GetMotionType())])(p, &body_manager);
		//(this->*draw_body_table[static_cast<int>(p.EMotionType())])(p, body_manager.GetBodyDebugInfo(p));
		if (ImGui::Button("Delete"))
			physics_world->RemoveBody(id);
		ImGui::PopID();
	}
}

void EditorUI::DrawDistanceConstraintOverlayUniqueProps(vx::DistanceConstraint& constraint)
{
	Vec3 _p = constraint.LocalAnchorA();
	if (ImGui::DragFloat3("Local Anchor A", &_p[0], 0.01f))
		constraint.SetLocalAnchorA(_p);
	_p = constraint.LocalAnchorB();
	ImGui::DragFloat3("Local Anchor B", &_p[0], 0.01f);
	constraint.SetLocalAnchorB(_p);

	float min_dist = constraint.MinDistance();
	float max_dist = constraint.MaxDistance();
	bool updated_dist = ImGui::DragFloat("Min Distance", &min_dist, 0.1f);
	updated_dist |= ImGui::DragFloat("Max Distance", &max_dist, 0.1f);
	if (updated_dist)
		constraint.SetDistance(min_dist, max_dist);

	ImGui::Text("Accumulated Lambda: %f", constraint.GetAccumulatedLambda());

	if(ImGui::TreeNode("Spring Setting"))
	{
		float v = constraint.SpringFrequency();
		if (ImGui::SliderAngle("mFrequency [Hz:Rad/sec]", &v, 0.0f))
			constraint.SetSpringFrequency(v);

		v = constraint.SpringDampingRatio();
		if (ImGui::DragFloat("Damping Ratio", &v, 0.01f))
			constraint.SetSpringDampingRatio(v);

		ImGui::TreePop();
	}
}

void EditorUI::DrawPointConstraintOverlayUniqueProps(vx::PointConstraint& constraint)
{
	Vec3 _p = constraint.LocalAnchorA();
	if (ImGui::DragFloat3("Local Anchor A", &_p[0], 0.01f))
		constraint.SetLocalAnchorA(_p);
	_p = constraint.LocalAnchorB();
	ImGui::DragFloat3("Local Anchor B", &_p[0], 0.01f);
	constraint.SetLocalAnchorB(_p);

	ImGui::Checkbox("Has Velocity Bias", &constraint.mHasVelocityBias);
	ImGui::DragFloat("Error treshold", &constraint.mErrorTreshold);

	ImGui::Text("Accumulated Lambda: %s", constraint.GetAccumulatedLambda().ToString().c_str());
}

void EditorUI::DrawConstraintsOverlayItems(vx::BodyManager& body_manager, std::vector<vx::Constraint*>& constraints)
{
	vx::uint32 count = 0;
	for(size_t i = 0; i < constraints.size(); ++i)
	{
		vx::Constraint* c = constraints[i];
		ImGui::PushID(c);
		vx::StackString<32> text;
		text << ++count << " Type: " << c->TypeName();
		ImGui::SeparatorText(text.Data());
		ImGui::Text("Idx: %d", c->ConstraintIdx());
		//two body constraint 
		Body* bA = c->BodyA();
		Body* bB = c->BodyB();

		if(bA && bB)
		{
			ImGui::Text("Body A: [%s].\nBody B: [%s].",
				body_manager.GetBodyDebugName(*bA),
				body_manager.GetBodyDebugName(*bB));
		}


		switch (c->Type())
		{
		case vx::ConstraintType::Distance:
			DrawDistanceConstraintOverlayUniqueProps(*(vx::DistanceConstraint*)(c));
			break;
		case vx::ConstraintType::Point:
			DrawPointConstraintOverlayUniqueProps(*(vx::PointConstraint*)(c));
			break;
		}
		ImGui::PopID();
	}
}

void EditorUI::HelpInformation(const char* desc, bool show_icon)
{
	if(show_icon)
	{
		ImGui::SameLine();
		ImGui::TextDisabled("(?)");
	}
	if (ImGui::BeginItemTooltip())
	{
		ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
		ImGui::TextUnformatted(desc);
		ImGui::PopTextWrapPos();
		ImGui::EndTooltip();
	}
}

bool EditorUI::EditQuatWithDrag(vx::Quat& quat, bool& editing, vx::Vec2& pad_size)
{
	ImVec2 drag_panel_size = ImVec2(pad_size.X(), pad_size.Y());
	static float drag_senstitivity = 0.001f;
	static int drag_speed = 5;
	static bool invert_x = false;
	static bool invert_y = false;

	//ImGui::Button("quat_editor", drag_panel_size);
	ImGui::InvisibleButton("##quat_editor", drag_panel_size);

	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	ImVec2 min = ImGui::GetItemRectMin();
	ImVec2 max = ImGui::GetItemRectMax();
	draw_list->AddRect(min, max, vx::Colour(1, 1, 1, 1.0f));

	//mouse drag
	if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0))
	{
		vx::Colour col = vx::Colour(0.0f, 0.0f, 1.0f, 1.0f);
		draw_list->AddRect(min, max, col);
		ImVec2 dt_drag = ImGui::GetMouseDragDelta();

		//dt drag -> rot angle
		float dt_pitch = dt_drag.y * drag_senstitivity * drag_speed;
		float dt_yaw = dt_drag.x * drag_senstitivity * drag_speed;// *(invert_x) ? -1.0f : 1.0f;

		dt_yaw *= (invert_x) ? -1.0f : 1.0f;
		dt_pitch *= (invert_y) ? 1.0f : -1.0f;

		dt_yaw = fmod(dt_yaw + vx::kPi, vx::kTau) - vx::kPi;
		dt_pitch = fmod(dt_pitch + vx::kPi, vx::kTau) - vx::kPi;

		vx::Quat dq = vx::Quat::FromEulerAngle(dt_pitch, dt_yaw, 0.0f);
		quat = (dq * quat).Normalised();

		ImGui::ResetMouseDragDelta();
		editing = true;
	}
	else
		editing = false;
	ImGui::Text("Quat: (%.3f, %.3f, %.3f, %.3f)", quat.X(), quat.Y(), quat.Z(), quat.W());
	ImGui::DragFloat("Drag sensitivity", &drag_senstitivity, 0.1f, 0.0f, 0.0f, "%.5f");
	//ImGui::DragFloat4("Quat", &quat[0], 0.01f);
	ImGui::SliderInt("Drag Speed", &drag_speed, 1, 5);
	ImGui::SetCursorScreenPos(ImVec2(min.x + drag_panel_size.x + 5.0f, min.y));
	ImGui::Checkbox("Invert X", &invert_x);
	ImGui::SameLine();
	ImGui::Checkbox("Invert Y", &invert_y);

	return editing;
}



bool EditorUI::EditEulerWithDrag(vx::Vec3& euler, bool& editing, vx::Vec2& pad_size, const void* tex)
{
	ImVec2 drag_panel_size = ImVec2(pad_size.X(), pad_size.Y());
	static float drag_senstitivity = 0.5f;
	static int drag_speed = 1;
	static bool invert_x = false;
	static bool invert_y = false;

	//ImGui::Button("quat_editor", drag_panel_size);
	ImGui::InvisibleButton("##euler_editor", drag_panel_size);

	ImDrawList* draw_list = ImGui::GetWindowDrawList();
	ImVec2 min = ImGui::GetItemRectMin();
	ImVec2 max = ImGui::GetItemRectMax();
	draw_list->AddRect(min, max, vx::Colour(1, 1, 1, 1.0f));
	Texture* tex_buff = (Texture*)(tex);
	//Texture* tex_buff = static_cast<Texture*>(tex);
	if (tex_buff && tex_buff->IsValid())
	{
		draw_list->AddImage((ImTextureID)(intptr_t)tex_buff->ID(),
			min, max, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
	}

	//mouse drag
	if (ImGui::IsItemActive() && ImGui::IsMouseDragging(0))
	{
		vx::Colour col = vx::Colour(0.0f, 0.0f, 1.0f, 1.0f);
		draw_list->AddRect(min, max, col);
		ImVec2 dt_drag = ImGui::GetMouseDragDelta();

		//dt drag -> rot angle
		float dt_pitch = dt_drag.y * drag_senstitivity * drag_speed;
		float dt_yaw = dt_drag.x * drag_senstitivity * drag_speed;// *(invert_x) ? -1.0f : 1.0f;

		dt_yaw *= (invert_x) ? -1.0f : 1.0f;
		dt_pitch *= (invert_y) ? 1.0f : -1.0f;

		euler += vx::Vec3(dt_pitch, dt_yaw, 0.0f);

		ImGui::ResetMouseDragDelta();
		editing = true;
	}
	else
		editing = false;
	ImGui::Text("Euler: %s", euler.ToString().c_str());
	DragFloat("Drag sensitivity", &drag_senstitivity, 0.05f);
	//ImGui::DragFloat4("Quat", &quat[0], 0.01f);
	SliderInt("Drag Speed", &drag_speed, 1, 5);
	ImGui::DragFloat2("Pad Size", &pad_size[0], 0.1f);
	ImGui::SetCursorScreenPos(ImVec2(min.x + drag_panel_size.x + 5.0f, min.y));
	ImGui::Checkbox("Invert X", &invert_x);
	ImGui::SameLine();
	ImGui::Checkbox("Invert Y", &invert_y);

	return editing;
}



bool EditorUI::ColourEdit3(const char* label, vx::Colour& c)
{
	vx::Vec4 v = c.ToVec4();
	bool changed = ImGui::ColorEdit3(label, &v[0]);
	if (changed)
		c.ToColour(&v[0], true);
	return changed;
}

bool EditorUI::ColourEdit4(const char* label, vx::Colour& c)
{
	vx::Vec4 v = c.ToVec4();
	bool changed = ImGui::ColorEdit4(label, &v[0]);
	if (changed)
		c.ToColour(&v[0], true);
	return changed;
}

bool EditorUI::InternalCombo(const char* label, int* current_item, const char* items_separated_by_zeros, int height_in_items)
{
	int items_count = 0;
	const char* p = items_separated_by_zeros;       // FIXME-OPT: Avoid computing this, or at least only when combo is open
	while (*p)
	{
		p += strlen(p) + 1;
		items_count++;
	}


	auto Items_Single_String_Getter = [](void* data, int idx)
	{
		const char* items_separated_by_zeros = (const char*)data;
		int items_count = 0;
		const char* p = items_separated_by_zeros;
		while (*p)
		{
			if (idx == items_count)
				break;
			p += strlen(p) + 1;
			items_count++;
		}
		return *p ? p : nullptr;
	};

	bool value_changed = ImGui::Combo(label, current_item, Items_Single_String_Getter, (void*)items_separated_by_zeros, items_count, height_in_items);
	return value_changed;
}

void EditorUI::DrawBodyFlags(vx::BodySimphaseFlags flags)
{

	//auto Flag_Status = [&](const char* label, vx::EBodyDebugFlags bit, ImVec4 active_colour)
	//	{

	//	};


	auto Display_Bit = [&](const char* label, vx::BodySimphaseFlags bit)
	{
		bool v = vx::Contains(flags, bit);
		ImGui::Checkbox(label, &v);
	};

	ImGui::BeginDisabled();
	Display_Bit("In Broadphase Pair", vx::BodySimphaseFlags::InBroadphase);
	Display_Bit("In Narrowphase", vx::BodySimphaseFlags::InNarrowphase);
	Display_Bit("Active Collision", vx::BodySimphaseFlags::IsColliding);
	Display_Bit("Static Contact", vx::BodySimphaseFlags::IsTouchingStatic);
	ImGui::EndDisabled();
}

bool EditorUI::DrawAllowedDofFlags(vx::DynamicsDofs& flags)
{
	if (ImGui::TreeNodeEx("Allowed Degrees of freedom", kTreeNodeFlags))
	{
		int _flags = int(flags);
		bool toggled = ImGui::CheckboxFlags("All", &_flags, int(vx::DynamicsDofs::All));
		ImGui::Text("Translation: ");
		ImGui::SameLine();
		toggled |= ImGui::CheckboxFlags("X", &_flags, int(vx::DynamicsDofs::TranslateX));
		ImGui::SameLine();
		toggled |= ImGui::CheckboxFlags("Y", &_flags, int(vx::DynamicsDofs::TranslateY));
		ImGui::SameLine();
		toggled |= ImGui::CheckboxFlags("Z", &_flags, int(vx::DynamicsDofs::TranslateZ));
		ImGui::Text("Rotation:     "); //could be bothered to make table; space to align with translation
		ImGui::PushID(&flags);
		ImGui::SameLine();
		toggled |= ImGui::CheckboxFlags("X", &_flags, int(vx::DynamicsDofs::RotationX));
		ImGui::SameLine();
		toggled |= ImGui::CheckboxFlags("Y", &_flags, int(vx::DynamicsDofs::RotationY));
		ImGui::SameLine();
		toggled |= ImGui::CheckboxFlags("Z", &_flags, int(vx::DynamicsDofs::RotationZ));
		ImGui::PopID();

		flags = vx::DynamicsDofs(_flags);

		ImGui::TreePop();
		return toggled;
	}
	return false;
}

