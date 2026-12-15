#pragma once

#include <utilities/math/math.hpp>
#include <external/config.hpp>

namespace settings {

	enum class ui_language : std::uint8_t
	{
		english,
		turkish
	};

	struct combat
	{
		struct ragebot
		{
			static constexpr auto k_group_count{ 6u };

			xui::setting enabled{ true, {}, "enabled", "ragebot" };

			struct weapon_group
			{
				xui::setting silent{ true, {}, "silent", "ragebot" };
				xui::setting no_spread{ false, {}, "no spread", "ragebot" };
				xui::setting doubletap{ false, {}, "doubletap", "ragebot" };
				xui::setting body_aim{ false, {}, "force b-aim", "ragebot" };
				xui::setting force_shot_air{ false, {}, "force shot in air", "ragebot" };
				xui::setting force_shot{ false, {}, "force shot on ground", "ragebot" };

				// Trigger-only: never writes view angles. Fires only when the
				// player's own crosshair is already within trigger_fov of the
				// resolved shot angle. Off after blank profile, so the normal
				// ragebot path is bit-for-bit unchanged unless enabled.
				xui::setting trigger_only{ false, {}, "trigger only", "ragebot" };
				config::val<float> trigger_fov{ 4.0f };

				// Penetration was always considered with no way to turn it off.
				// Off means only shots with a clear line are taken, which is what
				// you want when wallbangs are giving away your position.
				xui::setting autowall{ true, {}, "autowall", "ragebot" };

				config::val<float> max_fov{ 180.0f };

				config::val<int> hitchance{ 75 };
				config::val<int> min_damage{ 35 };

				config::val<int> min_damage_override_value{ 11 };
				xui::setting min_damage_override{ false, {}, "min damage override", "ragebot" };

				config::val<int> hitchance_override_value{ 75 };
				xui::setting hitchance_override{ false, {}, "hit chance override", "ragebot" };

			config::val<float> pointscale{ 85.0f };
			xui::setting dynamic_pointscale{ true, {}, "dynamic point scale", "ragebot" };
			xui::setting debug_multipoints{ false, {}, "debug multipoints", "ragebot" };

			config::bools<6> hitboxes{ { true, true, true, true, true, true } };

			void init( std::string_view cat )
			{
				const auto s = std::string( cat );

				this->silent.category = s;
				this->no_spread.category = s;
				this->doubletap.category = s;
				this->body_aim.category = s;
				this->force_shot_air.category = s;
				this->force_shot.category = s;
				this->trigger_only.category = s;
				this->autowall.category = s;
				this->min_damage_override.category = s;
				this->hitchance_override.category = s;
				this->dynamic_pointscale.category = s;
				this->debug_multipoints.category = s;

				this->max_fov.reg( s, "max fov" );
				this->trigger_fov.reg( s, "trigger fov" );
				this->hitchance.reg( s, "hit chance" );
				this->min_damage.reg( s, "min damage" );
				this->min_damage_override_value.reg( s, "min damage override value" );
				this->hitchance_override_value.reg( s, "hit chance override value" );
				this->pointscale.reg( s, "point scale" );
				this->hitboxes.reg( s, "hitboxes" );
			}

				void set_default_binds( )
				{
					this->force_shot_air.bind = { .key = VK_XBUTTON1, .mode = xui::bind_mode::hold_on };
					this->min_damage_override.bind = { .key = VK_XBUTTON2, .mode = xui::bind_mode::hold_on };
					this->hitchance_override.bind = { .key = VK_SPACE, .mode = xui::bind_mode::hold_on };
				}
			};

			std::array<weapon_group, k_group_count> groups{};

			ragebot( )
			{
				constexpr const char* weapon_names[ ]{ "pistol", "smg", "rifle", "shotgun", "sniper", "lmg" };

				for ( std::uint32_t i = 0; i < k_group_count; ++i )
				{
					this->groups[ i ].init( std::string( "ragebot - " ) + weapon_names[ i ] );
				}

				this->groups[ 0 ].set_default_binds( );
				this->groups[ 4 ].set_default_binds( );
			}

			weapon_group& get_group( std::uint32_t weapon_type )
			{
				const auto idx = weapon_type - cstypes::weapon_type::pistol;
				return this->groups[ idx < k_group_count ? idx : 2 ];
			}

			const weapon_group& get_group( std::uint32_t weapon_type ) const
			{
				const auto idx = weapon_type - cstypes::weapon_type::pistol;
				return this->groups[ idx < k_group_count ? idx : 2 ];
			}
		} m_ragebot{};

		struct legitbot
		{
			static constexpr auto k_group_count{ 6u };

			struct weapon_group
			{
				xui::setting aimbot{ false, { VK_XBUTTON2, xui::bind_mode::hold_on }, "aimbot", "legitbot" };
				config::val<float> fov{ 5.0f };
				config::val<int> smooth{ 5 };
				config::bools<5> hitboxes{ { true, false, false, false, false } };

				xui::setting rcs{ true, {}, "recoil control", "legitbot" };
				config::val<int> rcs_min{ 95 };
				config::val<int> rcs_max{ 105 };

				xui::setting standalone_rcs{ false, {}, "standalone rcs", "legitbot" };
				config::val<int> standalone_rcs_strength{ 100 };
				config::val<int> standalone_rcs_min{ 95 };
				config::val<int> standalone_rcs_max{ 105 };

				xui::setting triggerbot{ false, { VK_XBUTTON1, xui::bind_mode::hold_on }, "triggerbot", "legitbot" };
				config::val<int> trigger_delay{ 5 };
				config::val<int> trigger_hitchance{ 80 };
				xui::setting trigger_head_only{ false, {}, "trigger head only", "legitbot" };
				xui::setting give_me_your_seed{ false, {}, "trigger seed mode", "legitbot" };

				xui::setting autowall{ true, {}, "autowall", "legitbot" };
				config::val<int> min_damage{ 101 };

				xui::setting visualize_fov{ true, {}, "visualize fov", "legitbot" };
				config::col fov_color{ { 255, 255, 255, 150 } };

				void init( std::string_view cat )
				{
					const auto s = std::string( cat );

					this->aimbot.category = s;
					this->rcs.category = s;
					this->standalone_rcs.category = s;
					this->triggerbot.category = s;
					this->trigger_head_only.category = s;
					this->give_me_your_seed.category = s;
					this->autowall.category = s;
					this->visualize_fov.category = s;

					this->fov.reg( s, "fov" );
					this->smooth.reg( s, "smooth" );
					this->hitboxes.reg( s, "hitboxes" );
					this->rcs_min.reg( s, "rcs min" );
					this->rcs_max.reg( s, "rcs max" );
					this->standalone_rcs_strength.reg( s, "standalone rcs strength" );
					this->standalone_rcs_min.reg( s, "standalone rcs min" );
					this->standalone_rcs_max.reg( s, "standalone rcs max" );
					this->trigger_delay.reg( s, "trigger delay" );
					this->trigger_hitchance.reg( s, "trigger hitchance" );
					this->min_damage.reg( s, "min damage" );
					this->fov_color.reg( s, "fov color" );
				}
			};

			xui::setting enabled{ false, {}, "enabled", "legitbot" };
			std::array<weapon_group, k_group_count> groups{};

			legitbot( )
			{
				constexpr const char* weapon_names[ ]{ "pistol", "smg", "rifle", "shotgun", "sniper", "lmg" };

				for ( auto i = 0u; i < k_group_count; ++i )
				{
					this->groups[ i ].init( std::string( "legitbot - " ) + weapon_names[ i ] );
				}
			}

			weapon_group& get_group( std::uint32_t weapon_type )
			{
				const auto idx = weapon_type - cstypes::weapon_type::pistol;
				return this->groups[ idx < k_group_count ? idx : 2 ];
			}

			const weapon_group& get_group( std::uint32_t weapon_type ) const
			{
				const auto idx = weapon_type - cstypes::weapon_type::pistol;
				return this->groups[ idx < k_group_count ? idx : 2 ];
			}
		} m_legitbot{};

		struct antiaim
		{
			enum class pitch_mode : std::uint8_t
			{
				none,
				down,
				up
			};

			xui::setting enabled{ true, {}, "anti aim", "anti aim" };
			config::enm<pitch_mode> pitch{ pitch_mode::down, "anti aim", "pitch" };
			xui::setting auto_yaw_adjust{true, {}, "correct yaw to compensate for the models inherit sideways roll", "anti aim"};
			xui::setting manual_left{ false, { 'Z', xui::bind_mode::toggle }, "force left", "anti aim" };
			xui::setting manual_right{ false, { 'C', xui::bind_mode::toggle }, "force right", "anti aim" };
			xui::setting hide_shots{ true, {}, "hide onshot", "anti aim" };
			xui::setting avoid_backstab{ true, {}, "avoid backstab", "anti aim" };

			xui::setting direction_indicator{ true, {}, "direction indicator", "anti aim" };
			config::col direction_indicator_color{ { 173, 192, 255, 220 }, "anti aim", "direction indicator color" };
			xui::setting direction_indicator_glow{ true, {}, "direction indicator glow", "anti aim" };
			config::val<float> direction_indicator_glow_strength{ 0.55f, "anti aim", "direction indicator glow strength" };

			antiaim( )
			{
				this->manual_left.bind.excludes = &this->manual_right;
				this->manual_right.bind.excludes = &this->manual_left;
			}
		} m_antiaim{};

		struct quickpeek
		{
			xui::setting enabled{ false, { 'V', xui::bind_mode::hold_on }, "quick peek", "peek assistance" };
			config::col color{ { 173, 192, 255, 255 }, "peek assistance", "quick peek color" };
			config::col retrack_color{ { 255, 171, 234, 255 }, "peek assistance", "retracting color" };
		} m_quickpeek{};

		struct duckpeek
		{
			xui::setting enabled{ false, { VK_LMENU, xui::bind_mode::hold_on }, "duck peek", "peek assistance" };
		} m_duckpeek{};

		// Autostop brakes the player so accuracy can converge before the bot
		// takes its shot. Correct for a one-tap setup, wrong for an aggressive
		// one -- it is literally the pause between seeing a target and firing at
		// it. It ran unconditionally with no menu entry, so that wait could not
		// be removed at all.
		struct autostop_settings
		{
			xui::setting enabled{ true, {}, "autostop", "ragebot" };
		} m_autostop{};

		struct lagcomp_settings
		{
			config::val<int> max_backtrack_ticks{ 16, "ragebot", "max backtrack ticks" };
			xui::setting extrapolation{ true, {}, "extrapolation", "ragebot" };
			config::val<int> max_extrapolate_ticks{ 12, "ragebot", "max extrapolate ticks" };
		} m_lagcomp{};

		struct zeusbot
		{
			xui::setting enabled{ true, {}, "zeusbot", "other 'bots'" };
			xui::setting drop_after{ true, {}, "drop after", "zeusbot" };
			config::val<float> max_fov{ 180.0f, "zeusbot", "max fov" };
		} m_zeusbot{};

		struct autos
		{
			xui::setting revolver{ true, {}, "auto revolver", "autos" };
			xui::setting scope{ true, {}, "auto scope", "autos" };
		} m_autos{};

		struct knifebot
		{
			xui::setting enabled{ true, {}, "knifebot", "other 'bots'" };
			config::val<float> max_fov{ 180.0f, "knifebot", "max fov" };
		} m_knifebot{};

		struct penetration_crosshair
		{
			xui::setting enabled{ false, {}, "penetration crosshair", "pen crosshair" };
			config::col can_penetrate_fill{ { 173, 192, 255, 120 }, "pen crosshair", "can penetrate fill" };
			config::col can_penetrate_outline{ { 173, 192, 255, 210 }, "pen crosshair", "can penetrate outline" };
			config::col blocked_fill{ { 252, 217, 240, 80 }, "pen crosshair", "blocked fill" };
			config::col blocked_outline{ { 252, 217, 240, 160 }, "pen crosshair", "blocked outline" };
			xui::setting glow{ true, {}, "glow", "pen crosshair" };
			config::val<float> glow_strength{ 1.0f, "pen crosshair", "glow strength" };

			// World mode traces the aim ray and draws the marker on whatever it
			// lands on, oriented to that surface. The screen-centre square gave
			// no sense of where the shot actually goes or how far away it is.
			xui::setting world_space{ true, {}, "stick to surface", "pen crosshair" };
			config::val<float> world_size{ 9.0f, "pen crosshair", "surface marker size" };
			xui::setting show_damage{ true, {}, "show damage", "pen crosshair" };

			// Outline is a thin frame, filled is a translucent patch, both draws
			// the patch with a frame on top. Enum order matters: a blank profile
			// zeroes it, so the default has to sit first.
			enum class surface_style : int { both, outline, filled };
			config::enm<surface_style> world_style{ surface_style::both, "pen crosshair", "surface style" };
		} m_penetration_crosshair{};
	};

	struct esp
	{
		enum class cham_ids : std::uint8_t
		{
			liquid, metallic, matte, flat, bloom, outlines, glow, electric, distortion, hologram, pearl,
			liquid_ignorez, matte_ignorez, flat_ignorez, bloom_ignorez, outlines_ignorez, glow_ignorez, distortion_ignorez, hologram_ignorez,
			count
		};

		[[nodiscard]] static constexpr cham_ids visible_cham_material( cham_ids id ) noexcept
		{
			switch ( id )
			{
			case cham_ids::liquid_ignorez: return cham_ids::liquid;
			case cham_ids::matte_ignorez: return cham_ids::matte;
			case cham_ids::flat_ignorez: return cham_ids::flat;
			case cham_ids::bloom_ignorez: return cham_ids::bloom;
			case cham_ids::outlines_ignorez: return cham_ids::outlines;
			case cham_ids::glow_ignorez: return cham_ids::glow;
			case cham_ids::distortion_ignorez: return cham_ids::distortion;
			case cham_ids::hologram_ignorez: return cham_ids::hologram;
			case cham_ids::count: return cham_ids::matte;
			default: return id;
			}
		}

		[[nodiscard]] static constexpr cham_ids ignorez_cham_material( cham_ids id ) noexcept
		{
			switch ( id )
			{
			case cham_ids::liquid: return cham_ids::liquid_ignorez;
			case cham_ids::matte: return cham_ids::matte_ignorez;
			case cham_ids::flat: return cham_ids::flat_ignorez;
			case cham_ids::bloom: return cham_ids::bloom_ignorez;
			case cham_ids::outlines: return cham_ids::outlines_ignorez;
			case cham_ids::glow: return cham_ids::glow_ignorez;
			case cham_ids::distortion: return cham_ids::distortion_ignorez;
			case cham_ids::hologram: return cham_ids::hologram_ignorez;
			case cham_ids::liquid_ignorez:
			case cham_ids::matte_ignorez:
			case cham_ids::flat_ignorez:
			case cham_ids::bloom_ignorez:
			case cham_ids::outlines_ignorez:
			case cham_ids::glow_ignorez:
			case cham_ids::distortion_ignorez:
			case cham_ids::hologram_ignorez:
				return id;
			default:
				return cham_ids::flat_ignorez;
			}
		}

		struct chams_layer
		{
			xui::setting enabled{ false, {}, "chams layer", "chams" };
			config::col color{ { 255, 255, 255, 255 } };
			config::enm<cham_ids> material{ cham_ids::matte };

			void init( std::string_view cat, std::string_view layer_name )
			{
				const auto s = std::string( cat );
				this->enabled.name = std::string( layer_name );
				this->enabled.category = s;
				this->color.reg( s, std::string( layer_name ) + " color" );
				this->material.reg( s, std::string( layer_name ) + " material" );
			}
		};

		struct chams_config
		{
			xui::setting enabled{ false, {}, "chams", "chams" };
			chams_layer primary{};
			chams_layer secondary{};
			chams_layer overlay{};
		};

		struct glow_target
		{
			xui::setting enabled{ false, {}, "glow", "glow" };
			xui::setting health_based{};
			config::col color{ { 173, 192, 255, 75 } };
			config::col low_health_color{ { 255, 96, 96, 75 } };

			void init( std::string_view cat, std::string_view color_name = "color" )
			{
				this->color.reg( cat, color_name );
				this->low_health_color.reg( cat, "low health color" );
				this->health_based.name = "health based";
				this->health_based.category = std::string( cat );
			}
		};

		struct player
		{
			struct overlay
			{
				xui::setting enabled{ true, {}, "esp overlay", "esp" };

				struct box
				{
					enum class style_type : std::uint8_t { full, cornered };

					xui::setting enabled{};
					config::enm<style_type> style{ style_type::cornered };
					xui::setting fill{};
					xui::setting outline{};
					config::val<float> corner_length{ 10.0f };

					config::col visible_color{ { 255, 255, 255, 255 } };
					config::col occluded_color{ { 255, 184, 92, 255 } };

					box( ) = default;

					explicit box( const std::string& prefix )
						: enabled{ false, {}, "bounding box", prefix + " box" }
						, fill{ true, {}, "fill", prefix + " box" }
						, outline{ true, {}, "outline", prefix + " box" }
					{
						const auto cat = prefix + " box";
						this->style.reg( cat, "style" );
						this->corner_length.reg( cat, "corner length" );
						this->visible_color.reg( cat, "visible color" );
						this->occluded_color.reg( cat, "occluded color" );
					}
				};

				struct skeleton
				{
					enum class mode : std::uint8_t { normal, backtrack };

					xui::setting enabled{};
					config::enm<mode> type{ mode::backtrack };
					config::val<float> thickness{ 1.5f };

					config::col visible_color{ { 173, 192, 255, 255 } };
					config::col occluded_color{ { 220, 225, 240, 255 } };

					skeleton( ) = default;

					explicit skeleton( const std::string& prefix )
						: enabled{ false, {}, "skeleton", prefix + " skeleton" }
					{
						const auto cat = prefix + " skeleton";
						this->type.reg( cat, "mode" );
						this->thickness.reg( cat, "thickness" );
						this->visible_color.reg( cat, "visible color" );
						this->occluded_color.reg( cat, "occluded color" );
					}
				};

				struct health_bar
				{
					enum class position_type : std::uint8_t { left, top, bottom };

					xui::setting enabled{};
					config::enm<position_type> position{ position_type::left };
					xui::setting outline_setting{};
					xui::setting gradient{};
					xui::setting show_value{};
					xui::setting glow{};
					xui::setting show_armor{};

					config::col full_color{ { 173, 192, 255, 255 } };
					config::col low_color{ { 130, 145, 200, 255 } };
					config::col background_color{ { 0, 0, 0, 255 } };
					config::col outline_color{ { 0, 0, 0, 255 } };
					config::col text_color{ { 255, 255, 255, 255 } };
					config::col glow_color{ { 173, 192, 255, 255 } };
					config::val<float> glow_strength{ 0.55f };

					// Helmet gets its own colour so head protection is readable
					// without having to add a second indicator.
					config::col armor_color{ { 120, 200, 255, 255 } };
					config::col armor_helmet_color{ { 255, 214, 120, 255 } };

					health_bar( ) = default;

					explicit health_bar( const std::string& prefix )
						: enabled{ true, {}, "health bar", prefix + " health" }
						, outline_setting{ true, {}, "outline", prefix + " health" }
						, gradient{ true, {}, "gradient", prefix + " health" }
						, show_value{ true, {}, "show value", prefix + " health" }
						, glow{ true, {}, "glow", prefix + " health" }
						, show_armor{ true, {}, "armor strip", prefix + " health" }
					{
						const auto cat = prefix + " health";
						this->position.reg( cat, "position" );
						this->full_color.reg( cat, "full color" );
						this->low_color.reg( cat, "low color" );
						this->background_color.reg( cat, "background" );
						this->outline_color.reg( cat, "outline color" );
						this->text_color.reg( cat, "text color" );
						this->glow_color.reg( cat, "glow color" );
						this->glow_strength.reg( cat, "glow strength" );
						this->armor_color.reg( cat, "armor color" );
						this->armor_helmet_color.reg( cat, "armor helmet color" );
					}
				};

				struct ammo_bar
				{
					enum class position_type : std::uint8_t { left, top, bottom };

					// Blank profiles zero every enum, so the first entry has to be
					// the sensible default: rounds loaded plus spare magazines.
					enum class value_type : std::uint8_t { ammo_and_mags, ammo_and_clip };

					// Text only drops the bar entirely and just prints the count,
					// which reads better when several players are on screen.
					enum class render_style : std::uint8_t { bar, text };

					xui::setting enabled{};
					config::enm<position_type> position{ position_type::bottom };
					config::enm<value_type> value_display{ value_type::ammo_and_mags };
					config::enm<render_style> style{ render_style::bar };
					xui::setting outline_setting{};
					xui::setting gradient{};
					xui::setting show_value{};
					xui::setting glow{};

					config::col full_color{ { 255, 171, 234, 255 } };
					config::col low_color{ { 255, 210, 244, 255 } };
					config::col background_color{ { 0, 0, 0, 255 } };
					config::col outline_color{ { 0, 0, 0, 255 } };
					config::col text_color{ { 255, 255, 255, 255 } };
					config::col glow_color{ { 173, 192, 255, 255 } };
					config::val<float> glow_strength{ 0.55f };

					ammo_bar( ) = default;

					explicit ammo_bar( const std::string& prefix )
						: enabled{ true, {}, "ammo bar", prefix + " ammo" }
						, outline_setting{ true, {}, "outline", prefix + " ammo" }
						, gradient{ true, {}, "gradient", prefix + " ammo" }
						, show_value{ true, {}, "show value", prefix + " ammo" }
						, glow{ true, {}, "glow", prefix + " ammo" }
					{
						const auto cat = prefix + " ammo";
						this->position.reg( cat, "position" );
						this->value_display.reg( cat, "value display" );
						this->style.reg( cat, "style" );
						this->full_color.reg( cat, "full color" );
						this->low_color.reg( cat, "low color" );
						this->background_color.reg( cat, "background" );
						this->outline_color.reg( cat, "outline color" );
						this->text_color.reg( cat, "text color" );
						this->glow_color.reg( cat, "glow color" );
						this->glow_strength.reg( cat, "glow strength" );
					}
				};

				struct info_flags
				{
					enum flag : std::uint8_t
					{
						money = 0, armor, kit, scoped, defusing, flashed, ping, distance, count
					};

					xui::setting enabled{};
					config::bools<count> flags{ { false, false, false, true, true, true, true, false } };

					config::col money_color{ { 160, 210, 140, 255 } };
					config::col armor_color{ { 220, 225, 240, 255 } };
					config::col kit_color{ { 173, 192, 255, 255 } };
					config::col scoped_color{ { 220, 225, 240, 255 } };
					config::col defusing_color{ { 173, 192, 255, 255 } };
					config::col flashed_color{ { 240, 230, 170, 255 } };
					config::col distance_color{ { 185, 190, 205, 255 } };

					info_flags( ) = default;

					explicit info_flags( const std::string& prefix ) : enabled{ true, {}, "info flags", prefix + " flags" }
					{
						const auto cat = prefix + " flags";
						this->flags.reg( cat, "flags" );
						this->money_color.reg( cat, "money color" );
						this->armor_color.reg( cat, "armor color" );
						this->kit_color.reg( cat, "kit color" );
						this->scoped_color.reg( cat, "scoped color" );
						this->defusing_color.reg( cat, "defusing color" );
						this->flashed_color.reg( cat, "flashed color" );
						this->distance_color.reg( cat, "distance color" );
					}

					[[nodiscard]] bool has( flag f ) const { return this->flags[ f ]; }
				};

				struct name
				{
					xui::setting enabled{};
					xui::setting show_avatar{};
					config::col color{ { 255, 255, 255, 225 } };

					name( ) = default;

					explicit name( const std::string& prefix )
						: enabled{ true, {}, "name", prefix + " name" }
						, show_avatar{ true, {}, "steam avatar", prefix + " name" }
					{
						this->color.reg( prefix + " name", "color" );
					}
				};

				struct weapon
				{
					enum class display_type : std::uint8_t { text, icon, text_and_icon };

					xui::setting enabled{};
					config::enm<display_type> display{ display_type::icon };

					config::col text_color{ { 255, 255, 255, 225 } };
					config::col icon_color{ { 255, 255, 255, 225 } };

					weapon( ) = default;

					explicit weapon( const std::string& prefix ) : enabled{ true, {}, "weapon", prefix + " weapon" }
					{
						const auto cat = prefix + " weapon";
						this->display.reg( cat, "display" );
						this->text_color.reg( cat, "text color" );
						this->icon_color.reg( cat, "icon color" );
					}
				};

				struct oof_arrow
				{
					xui::setting enabled{};
					xui::setting glow{};
					config::val<float> width{ 20.0f };
					config::val<float> height{ 15.0f };
					config::val<float> radius_x{ 200.0f };
					config::val<float> radius_y{ 200.0f };
					config::val<float> glow_strength{ 1.0f };

					config::col visible_color{ { 255, 171, 234, 255 } };
					config::col occluded_color{ { 173, 192, 255, 255 } };

					oof_arrow( ) = default;

					explicit oof_arrow( const std::string& prefix ) : enabled{ true, {}, "oof arrow", prefix + " oof" }, glow{ true, {}, "glow", prefix + " oof" }
					{
						const auto cat = prefix + " oof";
						this->width.reg( cat, "width" );
						this->height.reg( cat, "height" );
						this->radius_x.reg( cat, "radius x" );
						this->radius_y.reg( cat, "radius y" );
						this->glow_strength.reg( cat, "glow strength" );
						this->visible_color.reg( cat, "visible color" );
						this->occluded_color.reg( cat, "occluded color" );
					}
				};

				box m_box{};
				skeleton m_skeleton{};
				health_bar m_health_bar{};
				ammo_bar m_ammo_bar{};
				info_flags m_info_flags{};
				name m_name{};
				weapon m_weapon{};
				oof_arrow m_oof_arrow{};

				overlay( ) = default;

				explicit overlay( const char* prefix, bool enabled_default = true )
					: overlay{ std::string{ prefix }, enabled_default }
				{
				}

				explicit overlay( const std::string& prefix, bool enabled_default = true )
					: enabled{ enabled_default, {}, "esp overlay", prefix }
					, m_box{ prefix }
					, m_skeleton{ prefix }
					, m_health_bar{ prefix }
					, m_ammo_bar{ prefix }
					, m_info_flags{ prefix }
					, m_name{ prefix }
					, m_weapon{ prefix }
					, m_oof_arrow{ prefix }
				{
				}
			};

			std::array<overlay, 2> m_overlay{ { overlay{ "esp enemy" }, overlay{ "esp team", false } } };

			struct chams
			{
				chams_config enemy
				{
					.enabled = { true, {}, "chams", "chams enemy" },
					.primary = {.enabled = { true, {}, "primary layer", "chams enemy" }, .color = { { 173, 192, 255, 150 }, "chams enemy", "primary color" }, .material = { cham_ids::flat, "chams enemy", "primary material" } },
					.secondary = {.enabled = { true, {}, "secondary layer", "chams enemy" }, .color = { { 255, 184, 92, 118 }, "chams enemy", "secondary color" }, .material = { cham_ids::flat_ignorez, "chams enemy", "secondary material" } }
				};
				chams_config enemy_ragdoll{ .enabled = { false, {}, "ragdoll chams", "chams enemy ragdoll" } };
				chams_config team{ .enabled = { false, {}, "chams", "chams team" } };
				chams_config team_ragdoll{ .enabled = { false, {}, "ragdoll chams", "chams team ragdoll" } };
				chams_config local
				{
					.enabled = { true, {}, "chams", "chams local" },
					.overlay = {.enabled = { true, {}, "overlay layer", "chams local" }, .color = { { 173, 192, 255, 175 }, "chams local", "overlay color" }, .material = { cham_ids::outlines, "chams local", "overlay material" } }
				};
				chams_config local_ragdoll{ .enabled = { false, {}, "ragdoll chams", "chams local ragdoll" } };

				chams_config backtrack
				{
					.enabled = { false, {}, "backtrack chams", "chams backtrack" },
					.primary = {.enabled = { false, {}, "primary layer", "chams backtrack" }, .color = { { 173, 192, 255, 25 }, "chams backtrack", "primary color" }, .material = { cham_ids::flat, "chams backtrack", "primary material" } },
					.secondary = {.enabled = { false, {}, "secondary layer", "chams backtrack" }, .color = { { 173, 192, 255, 255 }, "chams backtrack", "secondary color" }, .material = { cham_ids::outlines, "chams backtrack", "secondary material" } }
				};

				chams_config onshot
				{
					.enabled = { false, {}, "onshot chams",    "chams onshot" },
					.primary = {.enabled = { true,  {}, "primary layer",   "chams onshot" }, .color = { { 255, 100, 100, 200 }, "chams onshot", "primary color" }, .material = { cham_ids::flat, "chams onshot", "primary material" } },
					.secondary = {.enabled = { false, {}, "secondary layer", "chams onshot" }, .color = { { 255, 100, 100, 100 }, "chams onshot", "secondary color" }, .material = { cham_ids::flat_ignorez, "chams onshot", "secondary material" } },
					.overlay = {.enabled = { false, {}, "overlay layer",   "chams onshot" }, .color = { { 255, 100, 100, 255 }, "chams onshot", "overlay color" }, .material = { cham_ids::outlines, "chams onshot", "overlay material" } },
				};
				config::val<float> onshot_fade_time {0.8f, "chams onshot", "fade time"};
			} m_chams{};

			struct glow
			{
				glow_target enemy{ .enabled = { true, {}, "glow", "glow enemy" }, .color = { { 173, 192, 255, 40 }, "glow enemy", "color" } };
				glow_target enemy_ragdoll{ .enabled = { false, {}, "ragdoll glow", "glow enemy" }, .color = { { 173, 192, 255, 40 }, "glow enemy", "ragdoll color" } };
				glow_target team{ .enabled = { true, {}, "glow", "glow team" }, .color = { { 225, 225, 225, 40 }, "glow team", "color" } };
				glow_target team_ragdoll{ .enabled = { false, {}, "ragdoll glow", "glow team" }, .color = { { 173, 192, 255, 40 }, "glow team", "ragdoll color" } };
				glow_target local{ .enabled = { false, {}, "glow", "glow local" }, .color = { { 252, 217, 240, 50 }, "glow local", "color" } };
				glow_target local_ragdoll{ .enabled = { false, {}, "ragdoll glow", "glow local" }, .color = { { 173, 192, 255, 40 }, "glow local", "ragdoll color" } };
		} m_glow{};

	} m_player{};

		struct viewmodel
		{
			chams_config weapon
			{
				.enabled = { true, {}, "weapon chams", "viewmodel" },
				.overlay = {.enabled = { true, {}, "overlay layer", "viewmodel weapon" }, .color = { { 217, 173, 202, 175 }, "viewmodel weapon", "overlay color" }, .material = { cham_ids::glow, "viewmodel weapon", "overlay material" } }
			};
			chams_config arms
			{
				.enabled = { true, {}, "arms chams", "viewmodel" },
				.primary = {.enabled = { false, {}, "primary layer", "viewmodel arms" }, .color = { { 173, 192, 255, 255 }, "viewmodel arms", "primary color" }, .material = { cham_ids::outlines, "viewmodel arms", "primary material" } },
				.overlay = {.enabled = { true, {}, "overlay layer", "viewmodel arms" }, .color = { { 173, 192, 255, 255 }, "viewmodel arms", "overlay color" }, .material = { cham_ids::outlines, "viewmodel arms", "overlay material" } }
			};
		} m_viewmodel{};

		struct local_alpha
		{
			xui::setting enabled{ true, {}, "lower opacity", "chams local" };
			config::val<float> opacity{ 0.5f, "chams local", "opacity" };
			xui::setting only_scoped{ true, {}, "only when scoped", "chams local" };
		} m_local_alpha{};

		struct item
		{
			static constexpr auto k_group_count{ 6u };
			static constexpr const char* k_group_names[ ]{ "pistol", "smg", "rifle", "shotgun", "sniper", "utility" };

			struct overlay
			{
				struct group
				{
					enum class display_type : std::uint8_t { text, icon, text_and_icon };

					config::enm<display_type> display{ display_type::icon };
					config::val<float> max_distance{ 50.0f };
					config::col text_color{ { 255, 255, 255, 225 } };
					config::col icon_color{ { 255, 255, 255, 225 } };

					void init( std::string_view cat )
					{
						const auto s = std::string( cat );
						this->display.reg( s, "display" );
						this->max_distance.reg( s, "max distance" );
						this->text_color.reg( s, "text color" );
						this->icon_color.reg( s, "icon color" );
					}
				};

				xui::setting enabled{ true, {}, "item esp", "esp items" };
				xui::setting pistol{ false, {}, "pistol", "esp items" };
				xui::setting smg{ false, {}, "smg", "esp items" };
				xui::setting rifle{ false, {}, "rifle", "esp items" };
				xui::setting shotgun{ false, {}, "shotgun", "esp items" };
				xui::setting sniper{ true, {}, "sniper", "esp items" };
				xui::setting utility{ true, {}, "utility", "esp items" };

				std::array<group, k_group_count> groups{};

				overlay( )
				{
					for ( auto i = 0u; i < k_group_count; ++i )
					{
						this->groups[ i ].init( std::string( "esp items - " ) + k_group_names[ i ] );
					}

					this->groups[ 4 ].display = group::display_type::text_and_icon;
					this->groups[ 4 ].max_distance = 100.0f;
					this->groups[ 5 ].display = group::display_type::text_and_icon;
					this->groups[ 5 ].max_distance = 100.0f;
				}

				xui::setting& group_toggle( std::uint32_t id )
				{
					switch ( id )
					{
					case 0: return this->pistol;
					case 1: return this->smg;
					case 2: return this->rifle;
					case 3: return this->shotgun;
					case 4: return this->sniper;
					case 5: return this->utility;
					default: return this->pistol;
					}
				}

				[[nodiscard]] bool is_active( std::uint32_t group_id ) const
				{
					switch ( group_id )
					{
					case 0: return this->pistol.value;
					case 1: return this->smg.value;
					case 2: return this->rifle.value;
					case 3: return this->shotgun.value;
					case 4: return this->sniper.value;
					case 5: return this->utility.value;
					default: return false;
					}
				}

				group& get_group( std::uint32_t group_id )
				{
					return this->groups[ group_id < k_group_count ? group_id : 2 ];
				}

				const group& get_group( std::uint32_t group_id ) const
				{
					return this->groups[ group_id < k_group_count ? group_id : 2 ];
				}
			} m_overlay{};

			struct chams
			{
				xui::setting enabled{ true, {}, "item chams", "chams items" };
				xui::setting pistol{ false, {}, "pistol", "chams items" };
				xui::setting smg{ false, {}, "smg", "chams items" };
				xui::setting rifle{ false, {}, "rifle", "chams items" };
				xui::setting shotgun{ false, {}, "shotgun", "chams items" };
				xui::setting sniper{ true, {}, "sniper", "chams items" };
				xui::setting utility{ true, {}, "utility", "chams items" };

				std::array<chams_config, k_group_count> groups{};

				chams( )
				{
					for ( auto i = 0u; i < k_group_count; ++i )
					{
						const auto cat = std::string( "chams items - " ) + k_group_names[ i ];
						this->groups[ i ].primary.init( cat, "primary layer" );
						this->groups[ i ].secondary.init( cat, "secondary layer" );
					}

					this->groups[ 4 ].primary.enabled.value = true;
					this->groups[ 4 ].primary.color = { 173, 192, 255, 255 };
					this->groups[ 4 ].primary.material = cham_ids::flat;

					this->groups[ 5 ].primary.enabled.value = true;
					this->groups[ 5 ].primary.color = { 173, 192, 255, 255 };
					this->groups[ 5 ].primary.material = cham_ids::flat;
				}

				xui::setting& group_toggle( std::uint32_t id )
				{
					switch ( id )
					{
					case 0: return this->pistol;
					case 1: return this->smg;
					case 2: return this->rifle;
					case 3: return this->shotgun;
					case 4: return this->sniper;
					case 5: return this->utility;
					default: return this->pistol;
					}
				}

				[[nodiscard]] bool is_active( std::uint32_t group_id ) const
				{
					switch ( group_id )
					{
					case 0: return this->pistol.value;
					case 1: return this->smg.value;
					case 2: return this->rifle.value;
					case 3: return this->shotgun.value;
					case 4: return this->sniper.value;
					case 5: return this->utility.value;
					default: return false;
					}
				}

				chams_config& get_group( std::uint32_t group_id )
				{
					return this->groups[ group_id < k_group_count ? group_id : 2 ];
				}

				const chams_config& get_group( std::uint32_t group_id ) const
				{
					return this->groups[ group_id < k_group_count ? group_id : 2 ];
				}
			} m_chams{};

			struct glow
			{
				xui::setting enabled{ true, {}, "item glow", "glow items" };
				xui::setting pistol{ false, {}, "pistol", "glow items" };
				xui::setting smg{ false, {}, "smg", "glow items" };
				xui::setting rifle{ false, {}, "rifle", "glow items" };
				xui::setting shotgun{ false, {}, "shotgun", "glow items" };
				xui::setting sniper{ true, {}, "sniper", "glow items" };
				xui::setting utility{ true, {}, "utility", "glow items" };

				std::array<glow_target, k_group_count> groups{};

				glow( )
				{
					for ( auto i = 0u; i < k_group_count; ++i )
					{
						const auto cat = std::string( "glow items - " ) + k_group_names[ i ];
						this->groups[ i ].init( cat );
					}

					this->groups[ 4 ].color = { 173, 192, 255, 50 };
					this->groups[ 5 ].color = { 173, 192, 255, 50 };
				}

				xui::setting& group_toggle( std::uint32_t id )
				{
					switch ( id )
					{
					case 0: return this->pistol;
					case 1: return this->smg;
					case 2: return this->rifle;
					case 3: return this->shotgun;
					case 4: return this->sniper;
					case 5: return this->utility;
					default: return this->pistol;
					}
				}

				[[nodiscard]] bool is_active( std::uint32_t group_id ) const
				{
					switch ( group_id )
					{
					case 0: return this->pistol.value;
					case 1: return this->smg.value;
					case 2: return this->rifle.value;
					case 3: return this->shotgun.value;
					case 4: return this->sniper.value;
					case 5: return this->utility.value;
					default: return false;
					}
				}

				glow_target& get_group( std::uint32_t group_id )
				{
					return this->groups[ group_id < k_group_count ? group_id : 2 ];
				}

				const glow_target& get_group( std::uint32_t group_id ) const
				{
					return this->groups[ group_id < k_group_count ? group_id : 2 ];
				}
			} m_glow{};
		} m_item{};

		struct projectile
		{
			static constexpr auto k_group_count{ 6u };
			static constexpr const char* k_group_names[ ]{ "he grenade", "flashbang", "smoke", "molotov", "decoy", "inferno" };

			struct overlay
			{
				struct infernos
				{
					config::col fill_color{ { 173, 192, 255, 50 }, "esp inferno", "fill color" };
					config::col outline_color{ { 255, 171, 234, 150 }, "esp inferno", "outline color" };
					config::val<float> outline_thickness{ 1.5f, "esp inferno", "outline thickness" };
					xui::setting glow{ true, {}, "glow", "esp inferno" };
					config::val<float> glow_strength{ 0.55f, "esp inferno", "glow strength" };
				} m_infernos{};

				struct indicator
				{
					static constexpr auto k_group_count{ 3u };
					static constexpr const char* k_group_names[ ]{ "he grenade", "molotov", "inferno" };

					struct group
					{
						xui::setting enabled{ true, {}, "", "" };
						config::col arc_color{ { 173, 192, 255, 225 } };
						config::col icon_color{ { 255, 255, 255, 225 } };
						config::col background_color{ { 0, 0, 0, 175 } };
						xui::setting glow{ true, {}, "", "" };
						config::val<float> glow_strength{ 1.0f };

						void init( std::string_view cat )
						{
							const auto s = std::string( cat );
							this->enabled.name = std::string( cat );
							this->arc_color.reg( s, "arc color" );
							this->icon_color.reg( s, "icon color" );
							this->background_color.reg( s, "background color" );
							this->glow_strength.reg( s, "glow strength" );
						}
					};

					std::array<group, k_group_count> groups{};

					indicator( )
					{
						for ( auto i = 0u; i < k_group_count; ++i )
						{
							this->groups[ i ].init( std::string( "esp indicator - " ) + k_group_names[ i ] );
						}

						this->groups[ 2 ].arc_color = { 255, 171, 234, 225 };
					}

					group& get_group( std::uint32_t id )
					{
						return this->groups[ id < k_group_count ? id : 0 ];
					}

					const group& get_group( std::uint32_t id ) const
					{
						return this->groups[ id < k_group_count ? id : 0 ];
					}
				} m_indicator{};

				struct group
				{
					enum class display_type : std::uint8_t { text, icon, text_and_icon };

					config::enm<display_type> display{ display_type::text_and_icon };
					config::val<float> max_distance{ 100.0f };
					config::col text_color{ { 255, 255, 255, 225 } };
					config::col icon_color{ { 255, 255, 255, 225 } };

					void init( std::string_view cat )
					{
						const auto s = std::string( cat );
						this->display.reg( s, "display" );
						this->max_distance.reg( s, "max distance" );
						this->text_color.reg( s, "text color" );
						this->icon_color.reg( s, "icon color" );
					}
				};

				xui::setting enabled{ true, {}, "projectile esp", "esp projectiles" };
				xui::setting he_grenade{ true, {}, "he grenade", "esp projectiles" };
				xui::setting flashbang{ true, {}, "flashbang", "esp projectiles" };
				xui::setting smoke{ true, {}, "smoke", "esp projectiles" };
				xui::setting molotov{ true, {}, "molotov", "esp projectiles" };
				xui::setting decoy{ true, {}, "decoy", "esp projectiles" };
				xui::setting inferno{ true, {}, "inferno", "esp projectiles" };

				std::array<group, 5> groups{};

				overlay( )
				{
					for ( auto i = 0u; i < 5u; ++i )
					{
						this->groups[ i ].init( std::string( "esp projectiles - " ) + k_group_names[ i ] );
					}
				}

				xui::setting& group_toggle( std::uint32_t id )
				{
					switch ( id )
					{
					case 0: return this->he_grenade;
					case 1: return this->flashbang;
					case 2: return this->smoke;
					case 3: return this->molotov;
					case 4: return this->decoy;
					case 5: return this->inferno;
					default: return this->he_grenade;
					}
				}

				[[nodiscard]] bool is_active( std::uint32_t group_id ) const
				{
					switch ( group_id )
					{
					case 0: return this->he_grenade.value;
					case 1: return this->flashbang.value;
					case 2: return this->smoke.value;
					case 3: return this->molotov.value;
					case 4: return this->decoy.value;
					case 5: return this->inferno.value;
					default: return false;
					}
				}

				group& get_group( std::uint32_t group_id )
				{
					return this->groups[ group_id < 5 ? group_id : 0 ];
				}

				const group& get_group( std::uint32_t group_id ) const
				{
					return this->groups[ group_id < 5 ? group_id : 0 ];
				}
			} m_overlay{};

			struct tracers
			{

			} m_tracers{};
		} m_projectile{};

		struct other
		{
			xui::setting bomb_timer{ true, {}, "bomb timer", "other esp" };

			// The planted bomb is a C_PlantedC4, which the entity classifier does
			// not treat as an item, so item ESP never drew it. Handled here off
			// the planted_c4 global the bomb timer already reads.
			xui::setting c4_esp{ true, {}, "c4 esp", "other esp" };
			config::col c4_esp_color{ { 255, 138, 96, 255 }, "other esp", "c4 esp color" };
			xui::setting c4_esp_distance{ true, {}, "c4 distance", "other esp" };

			// Lethal blast ring projected on the ground, plus a pulse that speeds
			// up as the timer runs out. Turns the marker into something you can
			// judge a rotation against instead of just a dot.
			xui::setting c4_esp_blast_ring{ true, {}, "c4 blast ring", "other esp" };
			config::col c4_esp_blast_color{ { 255, 92, 92, 150 }, "other esp", "c4 blast color" };
			xui::setting c4_esp_pulse{ true, {}, "c4 pulse", "other esp" };

			xui::setting spectator_list{ true, {}, "spectator list", "other esp" };
			config::val<int> spectator_side{ 1, "other esp", "spectator side" };
		} m_other{};
	};

	struct changer
	{
		struct applied_skin
		{
			int paint_kit_id{};
			float wear{ 0.01f };
			int seed{};
			bool stattrak{};

			bool operator==( const applied_skin& ) const = default;
		};

		struct skin_map_field : config::custom_field
		{
			std::unordered_map<std::int16_t, applied_skin> data{};

			nlohmann::json serialize( ) const override
			{
				auto j = nlohmann::json::object( );
				for ( const auto& [def, s] : data )
				{
					j[ std::to_string( def ) ] = nlohmann::json
					{
						{"p", s.paint_kit_id},
						{"w", s.wear},
						{"s", s.seed},
						{"t", s.stattrak}
					};
				}

				return j;
			}

			void deserialize( const nlohmann::json& j ) override
			{
				data.clear( );

				if ( !j.is_object( ) )
				{
					return;
				}

				for ( auto it = j.begin( ); it != j.end( ); ++it )
				{
					try
					{
						const auto def = static_cast< std::int16_t >( std::stoi( it.key( ) ) );
						auto& s = data[ def ];
						s.paint_kit_id = it.value( ).value( "p", 0 );
						s.wear = it.value( ).value( "w", 0.01f );
						s.seed = it.value( ).value( "s", 0 );
						s.stattrak = it.value( ).value( "t", false );
					}
					catch ( ... ) {}
				}
			}
		};

		struct agent_selection_field : config::custom_field
		{
			std::int16_t ct_def{};
			std::int16_t t_def{};

			// A community model from a mounted addon, stored as its path rather
			// than an index: the scanned list changes with what is installed, so
			// an index saved today would point at a different model tomorrow.
			// Empty means "use the agent selection above".
			std::string custom_path{};

			nlohmann::json serialize( ) const override
			{
				return nlohmann::json
				{
					{ "ct", ct_def },
					{ "t", t_def },
					{ "custom", custom_path }
				};
			}

			void deserialize( const nlohmann::json& j ) override
			{
				if ( !j.is_object( ) )
				{
					return;
				}

				ct_def = j.value( "ct", static_cast< std::int16_t >( 0 ) );
				t_def = j.value( "t", static_cast< std::int16_t >( 0 ) );
				custom_path = j.value( "custom", std::string{} );
			}
		};

		skin_map_field skins{};
		agent_selection_field agents{};

		changer( )
		{
			config::detail::register_field( { .key = config::detail::make_key( "changer", "applied skins" ), .type = config::field_type::custom, .ptr = &skins, .count = 1 } );
			config::detail::register_field( { .key = config::detail::make_key( "changer", "agents" ), .type = config::field_type::custom, .ptr = &agents, .count = 1 } );
		}
	};

	struct misc
	{
		struct scoreboard_weapons
		{
			xui::setting enabled{ false, {}, "scoreboard weapons", "misc" };
			config::col color{ { 255, 255, 0, 255 }, "misc", "scoreboard weapons color" };
		} m_scoreboard_weapons{};

		struct name_changer
		{
			xui::setting clantag{ false, {}, "clantag", "name changer" };
			xui::setting override_name{ false, {}, "override name", "name changer" };
			config::str name{ "Player", "name changer", "name" };
		} m_name_changer{};

		struct rank_changer
		{
			// Rank lives on the server, so this only rewrites the copy the local
			// client renders. Nobody else sees the change -- it is a scoreboard
			// cosmetic, not a real rank.
			enum class rank_type : std::uint8_t { competitive, premier };

			xui::setting enabled{ false, {}, "rank changer", "rank changer" };
			config::enm<rank_type> type{ rank_type::competitive };
			config::val<float> competitive_rank{ 18.0f };
			config::val<float> premier_rating{ 30000.0f };
			config::val<float> wins{ 500.0f };

			rank_changer( )
			{
				this->type.reg( "rank changer", "type" );
				this->competitive_rank.reg( "rank changer", "competitive rank" );
				this->premier_rating.reg( "rank changer", "premier rating" );
				this->wins.reg( "rank changer", "wins" );
			}
		} m_rank_changer{};

		struct chat_spammer
		{
			// Blank profiles zero enums, so the first entry is the one worth
			// defaulting to.
			enum class source_type : std::uint8_t { discord, custom, booster };

#if YTPAVLOV_BOOSTER != 0
			xui::setting enabled{ true, {}, "chat spammer", "chat spammer" };
			config::enm<source_type> source{ source_type::booster };
#else
			xui::setting enabled{ false, {}, "chat spammer", "chat spammer" };
			config::enm<source_type> source{ source_type::discord };
#endif
			xui::setting team_only{ false, {}, "team only", "chat spammer" };
			config::str custom{ "", "chat spammer", "custom text" };
			config::val<float> interval{ 8.0f, "chat spammer", "interval" };

			chat_spammer( )
			{
				this->source.reg( "chat spammer", "source" );
			}
		} m_chat_spammer{};

		struct projectile_trajectory
		{
			xui::setting enabled{ true, {}, "projectile trajectory", "trajectory" };
			xui::setting straight_throw{ true, {}, "straight throw", "trajectory" };

			config::col held_color{ { 173, 192, 255, 255 }, "trajectory", "held color" };
			config::col thrown_color{ { 220, 225, 240, 255 }, "trajectory", "thrown color" };
			config::col will_deal_damage_held_color{ { 252, 217, 240, 255 }, "trajectory", "will damage held color" };
			config::col will_deal_damage_thrown_color{ { 252, 217, 240, 255 }, "trajectory", "will damage thrown color" };

			xui::setting glow{ true, {}, "glow", "trajectory" };
			config::val<float> glow_strength{ 1.0f, "trajectory", "glow strength" };

			// Landing marker. The trajectory line already ended in a 3.5 pixel
			// dot, which is legible only if you already know where to look --
			// and where the grenade lands is the one thing the line is drawn to
			// answer. These give the endpoint a footprint on the ground instead.
			// Corner landing view.
			//
			// Deliberately a top-down schematic rather than a second camera
			// render. A real picture-in-picture means drawing the scene from a
			// second viewpoint, which roughly doubles the frame's scene cost;
			// the probe measured 6.0 ms per frame, so that lands around 12 ms
			// and takes 166 fps down to about 83. This answers the same
			// question -- where does it land, while I am aiming at a wall --
			// for the cost of a few dozen lines, and it works when the landing
			// point is off screen or behind geometry, which a camera pointed
			// at a wall would not.
			xui::setting landing_panel{ false, {}, "landing panel", "trajectory" };
			config::val<float> landing_panel_size{ 190.0f, "trajectory", "landing panel size" };
			config::val<float> landing_panel_range{ 900.0f, "trajectory", "landing panel range" };
			xui::setting landing_panel_players{ true, {}, "landing panel players", "trajectory" };

			xui::setting landing_marker{ true, {}, "landing marker", "trajectory" };
			config::val<float> landing_radius{ 26.0f, "trajectory", "landing radius" };
			xui::setting landing_drop_line{ true, {}, "drop line", "trajectory" };
			xui::setting landing_distance{ true, {}, "landing distance", "trajectory" };
			config::col landing_color{ { 255, 190, 90, 235 }, "trajectory", "landing color" };
		} m_projectile_trajectory{};

		struct impacts
		{
			enum class sound_type : int { shop_click, home_click, bell, killcard, bullet_casing, coin_pickup, item_drop, popcan, key_press, custom };
			enum class marker_type : int { classic, damage, both };
			enum class bullet_impact_type : int { overlay, sparks, both };

			// Writes per-probe frame cost to the console every few seconds. Off
			// unless a stutter is being chased -- the probes themselves are two
			// timer reads, but the dump is chatty.
			xui::setting perf_probe{ false, {}, "perf probe", "impacts" };

			// Session stats panel. The numbers it shows already flow through
			// fire_gun on every shot, they were just never accumulated anywhere.
			xui::setting session_stats{ false, {}, "session stats", "impacts" };
			xui::setting session_stats_reset_on_map{ true, {}, "reset stats on map change", "impacts" };

			// Panel is the boxed layout: a card, a header, and a pill behind
			// every row. Minimal drops all of it for a left accent rule and bare
			// text, which reads as a feed rather than a widget.
			enum class log_style : int { minimal, panel };
			config::enm<log_style> log_look{ log_style::minimal, "impacts", "log style" };

			xui::setting hit_log{ true, {}, "hit logs", "impacts" };
			config::val<float> hit_log_duration{ 3.5f, "impacts", "hit log duration" };
			xui::setting console_log{ true, {}, "console logs", "impacts" };
			xui::setting chat_log{ false, {}, "chat logs", "impacts" };

			xui::setting miss_log{ true, {}, "miss logs", "impacts" };
			config::val<float> miss_log_duration{ 4.5f, "impacts", "miss log duration" };

			xui::setting hit_sound{ true, {}, "hit sound", "impacts" };
			config::enm<sound_type> hit_sound_type{ sound_type::killcard, "impacts", "hit sound type" };
			config::val<float> hit_sound_volume{ 25.0f, "impacts", "hit sound volume" };
			config::str custom_hit_sound{ "hit.wav", "impacts", "custom hit sound" };

			xui::setting death_sound{ true, {}, "death sound", "impacts" };
			config::enm<sound_type> death_sound_type{ sound_type::bell, "impacts", "death sound type" };
			config::val<float> death_sound_volume{ 20.0f, "impacts", "death sound volume" };
			config::str custom_death_sound{ "kill.wav", "impacts", "custom death sound" };

			xui::setting hit_effect{ true, {}, "hit effect", "impacts" };
			config::col hit_effect_color{ { 173, 192, 255, 255 }, "impacts", "hit effect color" };
			config::val<float> hit_effect_duration{ 0.75f, "impacts", "hit effect duration" };
			config::val<float> hit_effect_strength{ 60.0f, "impacts", "hit effect strength" };

			xui::setting death_effect{ true, {}, "death effect", "impacts" };
			config::col death_effect_color{ { 173, 192, 255, 255 }, "impacts", "death effect color" };

			// Floating damage numbers above whoever was hit: they pop, drift up
			// and fade. Separate from the hit log, which is a running list off to
			// the side and tells you nothing about where the shot landed.
			xui::setting damage_numbers{ false, {}, "damage numbers", "impacts" };
			config::col damage_number_color{ { 255, 214, 120, 255 }, "impacts", "damage number color" };
			config::col damage_number_kill_color{ { 255, 108, 108, 255 }, "impacts", "damage number kill color" };
			config::val<float> damage_number_duration{ 1.1f, "impacts", "damage number duration" };
			config::val<float> damage_number_rise{ 42.0f, "impacts", "damage number rise" };
			config::val<float> damage_number_scale{ 1.35f, "impacts", "damage number pop scale" };

			// Lightning strike on a kill. Ported from the older project, redrawn
			// against this renderer: a jagged bolt from the crosshair to the
			// victim that widens and fades out.
			xui::setting lightning{ false, {}, "kill lightning", "impacts" };
			config::col lightning_color{ { 199, 219, 255, 255 }, "impacts", "lightning color" };
			config::val<float> lightning_duration{ 0.35f, "impacts", "lightning duration" };
			config::val<float> lightning_thickness{ 2.0f, "impacts", "lightning thickness" };
			xui::setting lightning_on_hit{ false, {}, "lightning on hit", "impacts" };

			xui::setting bullet_impact_effect{ true, {}, "bullet impacts", "impacts" };
			config::enm<bullet_impact_type> bullet_impact_effect_type{ bullet_impact_type::overlay, "impacts", "bullet impact type" };
			config::col bullet_impact_effect_fill_color{ { 173, 192, 255, 85 }, "impacts", "bullet impact fill color" };
			config::col bullet_impact_effect_edge_color{ { 173, 192, 255, 255 }, "impacts", "bullet impact edge color" };
			config::col bullet_impact_effect_color_spark{ { 173, 192, 255, 255 }, "impacts", "bullet impact spark color" };
			config::val<float> bullet_impact_effect_duration{ 2.5f, "impacts", "bullet impact duration" };
			xui::setting bullet_impact_effect_glow{ true, {}, "glow", "bullet impacts" };
			config::val<float> bullet_impact_effect_glow_strength{ 1.0f, "bullet impacts", "glow strength" };

			xui::setting bullet_tracers{ false, {}, "bullet tracers", "impacts" };
			config::col bullet_tracer_color{ { 173, 192, 255, 255 }, "impacts", "bullet tracer color" };
			config::val<float> bullet_tracer_duration{ 0.5f, "impacts", "bullet tracer duration" };

			xui::setting hit_marker{ true, {}, "hit marker", "impacts" };
			config::enm<marker_type> hit_marker_type{ marker_type::classic, "impacts", "hit marker type" };
			config::val<float> hit_marker_duration{ 2.5f, "impacts", "hit marker duration" };
			config::col hit_marker_color{ { 255, 255, 255, 255 }, "impacts", "hit marker color" };
			xui::setting hit_marker_glow{ true, {}, "glow", "hit marker" };
			config::val<float> hit_marker_glow_strength{ 1.0f, "hit marker", "glow strength" };
		} m_impacts{};

		struct removals
		{
			xui::setting crosshair{ true, {}, "remove crosshair", "removals" };
			xui::setting scope{ true, {}, "remove scope", "removals" };
			xui::setting skybox_fog{ true, {}, "remove skybox fog", "removals" };
			xui::setting overhead{ true, {}, "remove overhead", "removals" };
			xui::setting legs{ true, {}, "remove legs", "removals" };
			xui::setting skybox_3d{ true, {}, "remove 3d skybox", "removals" };
			xui::setting recoil{ true, {}, "remove recoil", "removals" };
			xui::setting decals{ true, {}, "remove decals", "removals" };
			xui::setting smoke{ true, {}, "remove smoke", "removals" };
			config::val<float> flash_alpha{ 25.0f, "removals", "flash alpha" };
		} m_removals{};

		// Web radar. Off by default and never auto-started: it publishes your
		// match to another process, which is not something to switch itself on.
		struct radar_feed_cfg
		{
			xui::setting enabled{ false, {}, "web radar", "radar" };
		} m_radar_feed{};

		struct lineups_cfg
		{
			xui::setting enabled{ false, {}, "lineups", "lineups" };

			// Markers fade in with proximity, so a map with many saved spots
			// does not become a wall of rings the moment you spawn.
			config::val<float> range{ 2500.0f, "lineups", "range" };

			// Close enough to actually use the spot: the aim line appears only
			// here, because the direction to look is useless from across the map
			// and clutters everything if drawn anyway.
			config::val<float> aim_hint_range{ 220.0f, "lineups", "aim hint range" };

			config::col color{ { 255, 210, 120, 235 }, "lineups", "color" };

			// A key, because saving a line-up means standing in exactly the
			// right spot looking in exactly the right direction -- and opening
			// a menu to click a button moves the mouse, which moves the aim,
			// which is the one thing being recorded. The bind captures the
			// pose you are actually in.
			xui::setting save_key{ false, { 0, xui::bind_mode::hold_on }, "save lineup", "lineups" };
		} m_lineups{};

		struct camera
		{
			xui::setting change_fov{ true, {}, "custom fov", "camera" };
			config::val<float> fov{ 115.0f, "camera", "fov" };

			xui::setting scoped_fov_override{ false, {}, "scoped fov override", "camera" };
			config::val<float> scoped_fov{ 40.0f, "camera", "scoped fov" };

			xui::setting thirdperson{ true, { VK_MBUTTON, xui::bind_mode::toggle }, "thirdperson", "camera" };
			config::val<float> thirdperson_distance{ 85.0f, "camera", "thirdperson distance" };
			config::val<float> thirdperson_hull_size{ 12.0f, "camera", "thirdperson hull size" };

			xui::setting change_aspect_ratio{ false, {}, "custom aspect ratio", "camera" };
			config::val<float> aspect_ratio{ 1.333f, "camera", "aspect ratio" };

			// Grenade cam. Follows a grenade you threw until it detonates.
			//
			// Deliberately not a picture-in-picture panel: a corner view means
			// rendering the scene a second time, which is the same cost that
			// got the 3D model preview removed from this project. Steering the
			// view the game is already drawing costs one vector write -- the
			// same mechanism thirdperson uses.
			xui::setting grenade_camera{ false, {}, "grenade camera", "camera" };
			config::val<float> grenade_camera_distance{ 90.0f, "camera", "grenade camera distance" };
			config::val<float> grenade_camera_height{ 35.0f, "camera", "grenade camera height" };

			// Whose grenades the camera follows.
			//
			// Following teammates started as a bug -- `is_enemy` is false for
			// anyone on our side, so the "ours only" filter caught their throws
			// too. It turned out to be the more useful behaviour (watching where
			// a teammate's smoke actually lands is the whole point of a line-up
			// tool), so it is the default rather than something to fix.
			//
			// Order matters: the blank profile zeroes every enum, so the wanted
			// default has to sit at index 0.
			enum class grenade_cam_source : int { team, mine, everyone };
			config::enm<grenade_cam_source> grenade_camera_source{ grenade_cam_source::team, "camera", "grenade camera source" };
		} m_camera{};

		struct viewmodel_adjust
		{
			xui::setting enabled{ false, {}, "viewmodel adjust", "viewmodel" };
			config::val<float> offset_x{ 0.0f, "viewmodel", "offset x" };
			config::val<float> offset_y{ 0.0f, "viewmodel", "offset y" };
			config::val<float> offset_z{ 0.0f, "viewmodel", "offset z" };
			config::val<float> fov{ 68.0f, "viewmodel", "viewmodel fov" };
		} m_viewmodel_adjust{};

		struct hud
		{
			struct crosshair
			{
				xui::setting enabled{ true, {}, "crosshair overlay", "crosshair" };
				config::val<float> size{ 1.0f, "crosshair", "size" };
				config::val<float> outline{ 1.0f, "crosshair", "outline" };
				config::col color{ { 173, 192, 255, 255 }, "crosshair", "color" };
				config::col outline_color{ { 15, 15, 25, 200 }, "crosshair", "outline color" };
			} m_crosshair{};

			struct scope
			{
				xui::setting enabled{ true, {}, "scope overlay", "scope overlay" };
				config::val<float> line_length{ 125.0f, "scope overlay", "line length" };
				config::val<float> gap{ 8.0f, "scope overlay", "gap" };
				config::val<float> thickness{ 0.5f, "scope overlay", "thickness" };
				config::val<float> anim_speed{ 10.0f, "scope overlay", "anim speed" };
				config::col color{ { 173, 192, 255, 255 }, "scope overlay", "color" };
				xui::setting fade_in{ true, {}, "fade in", "scope overlay" };

				xui::setting glow{ true, {}, "glow", "scope overlay" };
				config::val<float> glow_strength{ 1.0f, "scope overlay", "glow strength" };
			} m_scope{};

			struct hat
			{
				enum class hat_type : std::uint8_t { kasa, bucket };

				xui::setting enabled{ false, {}, "hat", "hat" };
				config::enm<hat_type> type{ hat_type::kasa, "hat", "type" };
				config::col color{ { 255, 171, 234, 160 }, "hat", "color" };
				config::col secondary_color{ { 173, 192, 255, 160 }, "hat", "secondary color" };
				xui::setting glow{ true, {}, "glow", "hat" };
				config::val<float> glow_strength{ 1.0f, "hat", "glow strength" };
			} m_hat{};

			struct velocity
			{
				xui::setting counter{ false, {}, "pavlov counter", "pavlov hud" };
				xui::setting chart{ false, {}, "pavlov chart", "pavlov hud" };
				config::col color{ { 173, 192, 255, 255 }, "pavlov hud", "color" };
				config::val<float> bottom_offset{ 80.0f, "pavlov hud", "bottom offset" };
				config::val<float> chart_width{ 200.0f, "pavlov hud", "chart width" };
				config::val<float> chart_height{ 44.0f, "pavlov hud", "chart height" };
			} m_velocity{};
		} m_hud{};

		struct post_process
		{
			struct chromatic_aberration
			{
				xui::setting enabled{ false, {}, "chromatic aberration", "post process" };
				config::val<float> intensity{ 0.003f, "post process", "chromatic aberration intensity" };
			} m_chromatic_aberration{};
		} m_post_process{};

		struct dlight
		{
			xui::setting enabled{ false, {}, "dynamic light", "misc" };
			config::col color{ { 255, 255, 255, 255 }, "dlight", "color" };
			config::val<float> radius{ 300.0f, "dlight", "radius" };
			config::val<float> z_offset{ 2.0f, "dlight", "z offset" };
		} m_dlight{};

		struct autobuy
		{
			xui::setting enabled{ true, {}, "auto buy", "autobuy" };
			config::val<int> primary_weapon{ 3, "autobuy", "primary weapon" };
			config::val<int> secondary_weapon{ 3, "autobuy", "secondary weapon" };
			xui::setting armor{ true, {}, "armor", "autobuy" };
			xui::setting defuser{ true, {}, "defuser", "autobuy" };
			xui::setting taser{ true, {}, "taser", "autobuy" };
			config::bools<5> grenades{ { true, true, true, false, false }, "autobuy", "grenades" };
		} m_autobuy{};

	xui::setting preserve_killfeed{ true, {}, "preserve killfeed", "misc" };
	xui::setting reveal_radar{ true, {}, "reveal radar", "misc" };
	xui::setting disable_game_logs{ true, {}, "disable game logs", "misc" };
	config::val<int> menu_key{ VK_INSERT, "misc", "menu key" };
	config::enm<ui_language> language{ ui_language::english, "misc", "language" };

		struct watermark_cfg
		{
			xui::setting enabled  { true, {}, "watermark",       "watermark" };
			xui::setting show_fps { true, {}, "show fps",        "watermark" };
			xui::setting show_ping{ true, {}, "show ping",       "watermark" };
			xui::setting show_time{ true, {}, "show time",       "watermark" };
			xui::setting show_user{ true, {}, "show user",       "watermark" };
			xui::setting show_map { true, {}, "show map",        "watermark" };
			xui::setting show_tick{ true, {}, "show tick",       "watermark" };
			xui::setting show_velocity{ true, {}, "show pavlov", "watermark" };
		} m_watermark{};

		struct widgets_cfg
		{
			// Shared by the watermark and the keybind list so the two never
			// disagree. Pills is the row-of-chips layout every other menu uses;
			// glass is one translucent surface with hairline separators instead
			// of a filled chip behind every value.
			enum class panel_style : int { glass, pills };
			config::enm<panel_style> panel_look{ panel_style::glass, "widgets", "panel style" };

			enum class style : std::uint8_t { modern, classic, neo, glass };

			config::enm<style> widget_style{ style::modern, "widgets", "style" };
			xui::setting panel_shadows{ true, {}, "panel shadows", "widgets" };
			xui::setting unlock_positions{ false, {}, "move widgets", "widgets" };
			// Phrased as "hide" on purpose: blank profiles zero every setting,
			// so a positive "show" flag would start off and the column would be
			// invisible until somebody found the checkbox. Zero means visible.
			xui::setting hide_esp_preview{ false, {}, "hide esp preview", "widgets" };

			// Menu accent theme. The swatch used to live only in memory, so every
			// launch fell back to the first palette no matter what was picked.
			// Purple sits at zero because blank profiles zero every enum, which
			// makes it the value a fresh install actually starts on.
			// Order matters: a blank profile writes 0 to every enum, so whichever
			// theme should be the out-of-box look has to sit first. Names were
			// also wrong -- "red" was the neutral slate palette.
			enum class theme : std::uint8_t { slate, amber, violet, mint, ember };

			config::enm<theme> menu_theme{ theme::slate, "widgets", "menu theme" };

			// Panel placement is stored as a fraction of the screen rather than
			// pixels, so a layout arranged at one resolution does not end up off
			// screen at another. A negative value means "never moved, use the
			// panel's own default placement".
			struct anchor
			{
				config::val<float> x{ -1.0f };
				config::val<float> y{ -1.0f };

				void reg( std::string_view name )
				{
					const auto cat = std::string( "widget position" );
					this->x.reg( cat, std::string( name ) + " x" );
					this->y.reg( cat, std::string( name ) + " y" );
				}

				[[nodiscard]] bool placed( ) const
				{
					return this->x.value >= 0.0f && this->y.value >= 0.0f;
				}
			};

			anchor spectators{};
			anchor bomb{};
			anchor velocity{};
			anchor keybinds{};
			anchor logs{};
			anchor watermark{};
			anchor session_stats{};
			anchor landing_panel{};

			widgets_cfg( )
			{
				this->spectators.reg( "spectators" );
				this->bomb.reg( "bomb" );
				this->velocity.reg( "velocity" );
				this->keybinds.reg( "keybinds" );
				this->logs.reg( "logs" );
				this->watermark.reg( "watermark" );
				this->session_stats.reg( "session stats" );
				this->landing_panel.reg( "landing panel" );
			}

			struct glass_cfg
			{
				config::col text_color{ { 235, 238, 248, 255 }, "glass widget", "text color" };
				config::col icon_color{ { 173, 192, 255, 255 }, "glass widget", "icon color" };
				xui::setting per_stat_icon_colors{ false, {}, "per stat icon colors", "glass widget" };
				config::col logo_icon_color{ { 173, 192, 255, 255 }, "glass widget", "logo icon color" };
				config::col fps_icon_color{ { 173, 192, 255, 255 }, "glass widget", "fps icon color" };
				config::col ping_icon_color{ { 173, 192, 255, 255 }, "glass widget", "ping icon color" };
				config::col time_icon_color{ { 173, 192, 255, 255 }, "glass widget", "time icon color" };
				config::col vel_icon_color{ { 173, 192, 255, 255 }, "glass widget", "pavlov icon color" };
				config::col warn_text_color{ { 255, 92, 92, 255 }, "glass widget", "warn text color" };
				config::col warn_icon_color{ { 255, 92, 92, 255 }, "glass widget", "warn icon color" };
				config::val<int> ping_warn_threshold{ 80, "glass widget", "ping warn threshold" };
				config::col bg_color{ { 12, 14, 20, 155 }, "glass widget", "background color" };
				config::col shadow_color{ { 0, 0, 0, 255 }, "glass widget", "shadow color" };
				config::col avatar_ring_color{ { 255, 255, 255, 40 }, "glass widget", "avatar ring color" };
				config::val<float> blur_strength{ 1.0f, "glass widget", "blur strength" };
				config::val<float> shadow_strength{ 1.4f, "glass widget", "shadow strength" };
				config::val<float> shadow_spread{ 1.2f, "glass widget", "shadow spread" };
				config::val<float> icon_size{ 15.0f, "glass widget", "icon size" };
				config::val<float> pill_height{ 32.0f, "glass widget", "pill height" };
				config::val<float> section_gap{ 16.0f, "glass widget", "section gap" };
				config::val<float> pad_x{ 14.0f, "glass widget", "padding x" };
				xui::setting show_avatar{ true, {}, "show avatar", "glass widget" };
			} m_glass{};
		} m_widgets{};
	};

	struct movement
	{
		xui::setting bhop{ true, {}, "bhop", "movement" };
		xui::setting airstrafe{ true, {}, "airstrafe", "movement" };
		xui::setting airstrafe_fully_directional{ true, {}, "fully directional", "movement - airstrafe" };
		xui::setting jumpbug{ true, {}, "jumpbug", "movement" };
		xui::setting fastladder{ true, {}, "fastladder", "movement" };
		xui::setting edgejump{ false, { 'E', xui::bind_mode::hold_on}, "edgejump", "movement" };
		xui::setting edgestop{ false, { 'N', xui::bind_mode::hold_on}, "edgestop", "movement" };
		xui::setting edgebug{ false, {}, "edgebug", "movement" };
		/// 0..4 — matches jmp table order around \c loc_C80A3A in dump (mode dword selects case before the active path).
		config::val<int> edgebug_mode{ 1, "movement", "edgebug mode" };
		/// Analog of \c xmmword_E22CA4+0xC — extra subtick duck cycles (each cycle = press+release pair).
		config::val<int> edgebug_passes{ 1, "movement", "edgebug passes" };
		/// Adds jump up/down subticks like jumpbug after duck sequence (not in every dump path; optional).
		xui::setting edgebug_include_jump_steps{ false, {}, "edgebug jump steps", "movement" };
		xui::setting slowwalk{ false, { 'P', xui::bind_mode::hold_on}, "slowwalk", "movement" };
		config::val<float> slowwalk_speed{ 33.0f, "movement", "slowwalk speed" };

		struct test_strafer
		{
			xui::setting enabled{ false, {}, "test strafer", "movement" };
		} m_test_strafer{};

		struct velocity_debug
		{
			xui::setting enabled{ false, {}, "pavlov debug", "movement" };
			xui::setting reset_on_land{ true, {}, "reset peak on land", "movement - pavlov debug" };
		} m_velocity_debug{};
	};

	struct world
	{
		struct weather
		{
			enum class weather_type : std::uint8_t { snow, rain, stars };

			xui::setting enabled{ false, {}, "weather", "weather" };
			config::enm<weather_type> type{ weather_type::snow, "weather", "type" };
			config::col color{ { 117, 120, 142, 144 }, "weather", "color" };

			xui::setting fog_enabled{ false, {}, "fog", "weather" };
			config::val<float> fog_density{ 0.5f, "weather", "fog density" };
			config::val<float> fog_anisotropy{ 0.5f, "weather", "fog anisotropy" };
			config::val<float> fog_draw_distance{ 8000.0f, "weather", "fog draw distance" };
			config::col fog_color{ { 160, 175, 210, 255 }, "weather", "fog color" };

			xui::setting wetness{ false, {}, "wetness", "weather" };
			config::val<float> wetness_density{ 1.8f, "weather", "wetness density" };
			config::val<float> wetness_speed{ 0.8f, "weather", "wetness speed" };

			xui::setting wind{ false, {}, "wind", "weather" };
			config::val<float> wind_strength{ 3.0f, "weather", "wind strength" };
			config::val<float> wind_direction{ 0.0f, "weather", "wind direction" };
			config::val<float> wind_turbulence{ 1.0f, "weather", "wind turbulence" };
		} m_weather{};

		struct scene
		{
			struct skyboxing
			{
				xui::setting custom_skybox{ false, {}, "skybox material", "scene" };
				config::val<int> selected_skybox{ 0, "scene", "selected skybox" };

				xui::setting custom_color{ false, {}, "skybox color", "scene" };
				config::col skybox_color{ { 249, 103, 206, 255 }, "scene", "skybox color value" };
				config::col cloud_color{ { 173, 192, 255, 0 }, "scene", "cloud color" };
				config::col sun_color{ { 173, 192, 255, 0 }, "scene", "sun color" };
			};

			skyboxing skybox{};

			xui::setting lighting{ false, {}, "lighting", "scene" };
			config::col lighting_color{ { 173, 192, 255, 255 }, "scene", "lighting color" };
			config::val<float> lighting_intensity{ 0.85f, "scene", "lighting intensity" };
			config::vec3 lighting_rotation{ { -0.9f, 0.3f, 0.2f }, "scene", "lighting rotation" };

			xui::setting world_setting{ false, {}, "world color", "scene" };
			config::col world_color{ { 115, 125, 160, 255 }, "scene", "world color value" };

			xui::setting bloom{ false, {}, "bloom", "scene" };
			config::val<float> bloom_value{ 2.0f, "scene", "bloom value" };

			xui::setting gamma{ false, {}, "gamma", "scene" };
			config::val<float> gamma_value{ 2.2f, "scene", "gamma value" };

			xui::setting dof{ false, {}, "depth of field", "scene" };
			config::val<float> dof_near_blurry{ 0.0f, "scene", "dof near blurry" };
			config::val<float> dof_near_crisp{ 5.0f, "scene", "dof near crisp" };
			config::val<float> dof_far_crisp{ 600.0f, "scene", "dof far crisp" };
			config::val<float> dof_far_blurry{ 1400.0f, "scene", "dof far blurry" };

			xui::setting ambient{ false, {}, "ambient", "scene" };
			config::col ambient_color{ { 233, 145, 255, 255 }, "scene", "ambient color" };
			config::val<float> ambient_intensity{ 1.1f, "scene", "ambient intensity" };
		} m_scene{};
	};

	inline combat g_combat{};
	inline esp g_esp{};
	inline changer g_changer{};
	inline misc g_misc{};
	inline movement g_movement{};
	inline world g_world{};

	inline void finalize_binds( )
	{
		auto& aa = g_combat.m_antiaim;
		aa.manual_left.bind.excludes = &aa.manual_right;
		aa.manual_right.bind.excludes = &aa.manual_left;

		if ( aa.manual_left.value && aa.manual_right.value )
		{
			aa.manual_right.value = false;
			aa.manual_right.bind.active = false;
		}

		auto normalize_chams = [ ]( esp::chams_config& cfg )
			{
				if ( cfg.enabled.value &&
					!cfg.primary.enabled.value &&
					!cfg.secondary.enabled.value &&
					!cfg.overlay.enabled.value )
				{
					cfg.primary.enabled.value = true;
				}

				const auto normalize_material = [ ]( esp::chams_layer& layer, esp::cham_ids fallback )
					{
						if ( static_cast< std::uint8_t >( layer.material.value ) >=
							static_cast< std::uint8_t >( esp::cham_ids::count ) )
						{
							layer.material.value = fallback;
						}
					};

				normalize_material( cfg.primary, esp::cham_ids::matte );
				normalize_material( cfg.secondary, esp::cham_ids::flat_ignorez );
				normalize_material( cfg.overlay, esp::cham_ids::outlines );

				cfg.primary.material.value = esp::visible_cham_material( cfg.primary.material.value );
				cfg.secondary.material.value = esp::ignorez_cham_material( cfg.secondary.material.value );
				cfg.overlay.material.value = esp::visible_cham_material( cfg.overlay.material.value );
			};

		auto& chams = g_esp.m_player.m_chams;
		const std::array chams_configs{
			&chams.enemy, &chams.enemy_ragdoll,
			&chams.team, &chams.team_ragdoll,
			&chams.local, &chams.local_ragdoll,
			&chams.backtrack, &chams.onshot,
			&g_esp.m_viewmodel.weapon, &g_esp.m_viewmodel.arms
		};

		for ( auto* cfg : chams_configs )
		{
			normalize_chams( *cfg );
		}

		auto replace_color = [ ]( config::col& setting, const xdraw::color& from, const xdraw::color& to )
			{
				const auto& value = setting.value;
				if ( value.r == from.r && value.g == from.g && value.b == from.b && value.a == from.a )
				{
					setting.value = to;
				}
			};

		replace_color( chams.enemy.secondary.color,
			{ 255, 208, 243, 118 }, { 255, 184, 92, 118 } );

		for ( auto& overlay : g_esp.m_player.m_overlay )
		{
			// Blank/legacy profiles stored zero for this enum, which means text.
			// Keep player weapon ESP icon-first after initialization and imports.
			if ( overlay.m_weapon.display.value ==
				esp::player::overlay::weapon::display_type::text )
			{
				overlay.m_weapon.display.value =
					esp::player::overlay::weapon::display_type::icon;
			}

			replace_color( overlay.m_box.occluded_color,
				{ 255, 171, 234, 255 }, { 255, 184, 92, 255 } );
		}

		auto& item_overlay = g_esp.m_item.m_overlay;
		if ( !item_overlay.pistol.value && !item_overlay.smg.value &&
			!item_overlay.rifle.value && !item_overlay.shotgun.value &&
			!item_overlay.sniper.value && !item_overlay.utility.value )
		{
			item_overlay.pistol.value = true;
			item_overlay.smg.value = true;
			item_overlay.rifle.value = true;
			item_overlay.shotgun.value = true;
			item_overlay.sniper.value = true;
			item_overlay.utility.value = true;
		}

		for ( auto& group : item_overlay.groups )
		{
			if ( group.max_distance.value <= 0.0f )
			{
				group.max_distance.value = 50.0f;
			}

			if ( group.display.value == esp::item::overlay::group::display_type::text )
			{
				group.display.value = esp::item::overlay::group::display_type::icon;
			}
		}
	}

} // namespace settings
