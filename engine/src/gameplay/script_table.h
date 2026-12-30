/* written by tools/mission_adapter/native_table.py */
int n_ABORT_SCRIPTED_CONVERSATION(Thread *t, Val *a);
int n_ABSF(Thread *t, Val *a);
int n_ABSI(Thread *t, Val *a);
int n_ACTIVATE_SCRIPTED_CAMS(Thread *t, Val *a);
int n_ADD_AMMO_TO_CHAR(Thread *t, Val *a);
int n_ADD_ARMOUR_TO_CHAR(Thread *t, Val *a);
int n_ADD_BLIP_FOR_CAR(Thread *t, Val *a);
int n_ADD_BLIP_FOR_CHAR(Thread *t, Val *a);
int n_ADD_BLIP_FOR_CONTACT(Thread *t, Val *a);
int n_ADD_BLIP_FOR_COORD(Thread *t, Val *a);
int n_ADD_BLIP_FOR_OBJECT(Thread *t, Val *a);
int n_ADD_BLIP_FOR_PICKUP(Thread *t, Val *a);
int n_ADD_CAM_SPLINE_NODE(Thread *t, Val *a);
int n_ADD_FOLLOW_NAVMESH_TO_PHONE_TASK(Thread *t, Val *a);
int n_ADD_LINE_TO_CONVERSATION(Thread *t, Val *a);
int n_ADD_LINE_TO_MOBILE_PHONE_CALL(Thread *t, Val *a);
int n_ADD_NEW_CONVERSATION_SPEAKER(Thread *t, Val *a);
int n_ADD_SCORE(Thread *t, Val *a);
int n_ALTER_WANTED_LEVEL(Thread *t, Val *a);
int n_ALTER_WANTED_LEVEL_NO_DROP(Thread *t, Val *a);
int n_APPLY_FORCE_TO_CAR(Thread *t, Val *a);
int n_APPLY_FORCE_TO_OBJECT(Thread *t, Val *a);
int n_APPLY_FORCE_TO_PED(Thread *t, Val *a);
int n_ASIN(Thread *t, Val *a);
int n_ATTACH_CAM_TO_PED(Thread *t, Val *a);
int n_ATTACH_CAM_TO_VEHICLE(Thread *t, Val *a);
int n_ATTACH_OBJECT_TO_CAR(Thread *t, Val *a);
int n_ATTACH_OBJECT_TO_OBJECT(Thread *t, Val *a);
int n_ATTACH_OBJECT_TO_PED(Thread *t, Val *a);
int n_ATTACH_PED_TO_CAR(Thread *t, Val *a);
int n_BREAK_CAR_DOOR(Thread *t, Val *a);
int n_BURST_CAR_TYRE(Thread *t, Val *a);
int n_CAM_IS_SPHERE_VISIBLE(Thread *t, Val *a);
int n_CAN_CREATE_RANDOM_CHAR(Thread *t, Val *a);
int n_CAN_PLAYER_START_MISSION(Thread *t, Val *a);
int n_CAR_STILL_ON_RECORDED_PATH(Thread *t, Val *a);
int n_CEIL(Thread *t, Val *a);
int n_CHANGE_BLIP_COLOUR(Thread *t, Val *a);
int n_CHANGE_BLIP_DISPLAY(Thread *t, Val *a);
int n_CHANGE_CAR_COLOUR(Thread *t, Val *a);
int n_CHECK_STUCK_TIMER(Thread *t, Val *a);
int n_CLEAR_AREA(Thread *t, Val *a);
int n_CLEAR_AREA_OF_CARS(Thread *t, Val *a);
int n_CLEAR_AREA_OF_CHARS(Thread *t, Val *a);
int n_CLEAR_BIT(Thread *t, Val *a);
int n_CLEAR_CHAR_LAST_DAMAGE_ENTITY(Thread *t, Val *a);
int n_CLEAR_CHAR_SECONDARY_TASK(Thread *t, Val *a);
int n_CLEAR_CHAR_TASKS(Thread *t, Val *a);
int n_CLEAR_CHAR_TASKS_IMMEDIATELY(Thread *t, Val *a);
int n_CLEAR_HELP(Thread *t, Val *a);
int n_CLEAR_PED_NON_CREATION_AREA(Thread *t, Val *a);
int n_CLEAR_PRINTS(Thread *t, Val *a);
int n_CLEAR_RELATIONSHIP(Thread *t, Val *a);
int n_CLEAR_SEQUENCE_TASK(Thread *t, Val *a);
int n_CLEAR_SMALL_PRINTS(Thread *t, Val *a);
int n_CLEAR_THIS_PRINT(Thread *t, Val *a);
int n_CLEAR_WANTED_LEVEL(Thread *t, Val *a);
int n_CLOSE_ALL_CAR_DOORS(Thread *t, Val *a);
int n_CLOSE_GARAGE(Thread *t, Val *a);
int n_CLOSE_SEQUENCE_TASK(Thread *t, Val *a);
int n_COMPARE_STRING(Thread *t, Val *a);
int n_CONTROL_CAR_DOOR(Thread *t, Val *a);
int n_CONVERT_INT_TO_PLAYERINDEX(Thread *t, Val *a);
int n_COS(Thread *t, Val *a);
int n_CREATE_CAM(Thread *t, Val *a);
int n_CREATE_CAR(Thread *t, Val *a);
int n_CREATE_CHAR(Thread *t, Val *a);
int n_CREATE_CHAR_AS_PASSENGER(Thread *t, Val *a);
int n_CREATE_CHAR_INSIDE_CAR(Thread *t, Val *a);
int n_CREATE_CHECKPOINT(Thread *t, Val *a);
int n_CREATE_EMERGENCY_SERVICES_CAR(Thread *t, Val *a);
int n_CREATE_EMERGENCY_SERVICES_CAR_THEN_WALK(Thread *t, Val *a);
int n_CREATE_GROUP(Thread *t, Val *a);
int n_CREATE_MISSION_TRAIN(Thread *t, Val *a);
int n_CREATE_MONEY_PICKUP(Thread *t, Val *a);
int n_CREATE_OBJECT(Thread *t, Val *a);
int n_CREATE_OBJECT_NO_OFFSET(Thread *t, Val *a);
int n_CREATE_PICKUP(Thread *t, Val *a);
int n_CREATE_PICKUP_ROTATE(Thread *t, Val *a);
int n_CREATE_PICKUP_WITH_AMMO(Thread *t, Val *a);
int n_CREATE_RANDOM_CHAR(Thread *t, Val *a);
int n_CREATE_RANDOM_CHAR_AS_DRIVER(Thread *t, Val *a);
int n_CREATE_RANDOM_FEMALE_CHAR(Thread *t, Val *a);
int n_CREATE_RANDOM_MALE_CHAR(Thread *t, Val *a);
int n_DAMAGE_CHAR(Thread *t, Val *a);
int n_DELETE_ALL_TRAINS(Thread *t, Val *a);
int n_DELETE_CAR(Thread *t, Val *a);
int n_DELETE_CHAR(Thread *t, Val *a);
int n_DELETE_CHECKPOINT(Thread *t, Val *a);
int n_DELETE_MISSION_TRAIN(Thread *t, Val *a);
int n_DELETE_OBJECT(Thread *t, Val *a);
int n_DESTROY_ALL_CAMS(Thread *t, Val *a);
int n_DESTROY_CAM(Thread *t, Val *a);
int n_DESTROY_THREAD(Thread *t, Val *a);
int n_DETACH_OBJECT(Thread *t, Val *a);
int n_DETACH_PED(Thread *t, Val *a);
int n_DISPLAY_HUD(Thread *t, Val *a);
int n_DISPLAY_RADAR(Thread *t, Val *a);
int n_DISPLAY_TEXT(Thread *t, Val *a);
int n_DISPLAY_TEXT_WITH_2_NUMBERS(Thread *t, Val *a);
int n_DISPLAY_TEXT_WITH_NUMBER(Thread *t, Val *a);
int n_DOES_BLIP_EXIST(Thread *t, Val *a);
int n_DOES_CAM_EXIST(Thread *t, Val *a);
int n_DOES_CAR_HAVE_ROOF(Thread *t, Val *a);
int n_DOES_CHAR_EXIST(Thread *t, Val *a);
int n_DOES_GROUP_EXIST(Thread *t, Val *a);
int n_DOES_OBJECT_EXIST(Thread *t, Val *a);
int n_DOES_OBJECT_OF_TYPE_EXIST_AT_COORDS(Thread *t, Val *a);
int n_DOES_PICKUP_EXIST(Thread *t, Val *a);
int n_DOES_SCENARIO_EXIST_IN_AREA(Thread *t, Val *a);
int n_DOES_TEXT_LABEL_EXIST(Thread *t, Val *a);
int n_DOES_VEHICLE_EXIST(Thread *t, Val *a);
int n_DO_SCREEN_FADE_IN(Thread *t, Val *a);
int n_DO_SCREEN_FADE_IN_UNHACKED(Thread *t, Val *a);
int n_DO_SCREEN_FADE_OUT(Thread *t, Val *a);
int n_DO_SCREEN_FADE_OUT_UNHACKED(Thread *t, Val *a);
int n_DROP_OBJECT(Thread *t, Val *a);
int n_ENABLE_SCENE_STREAMING(Thread *t, Val *a);
int n_EXPLODE_CAR(Thread *t, Val *a);
int n_EXPLODE_CHAR_HEAD(Thread *t, Val *a);
int n_EXTINGUISH_CAR_FIRE(Thread *t, Val *a);
int n_EXTINGUISH_CHAR_FIRE(Thread *t, Val *a);
int n_EXTINGUISH_FIRE_AT_POINT(Thread *t, Val *a);
int n_FIND_TIME_POSITION_IN_RECORDING(Thread *t, Val *a);
int n_FIRE_PED_WEAPON(Thread *t, Val *a);
int n_FIRE_SINGLE_BULLET(Thread *t, Val *a);
int n_FIX_CAR(Thread *t, Val *a);
int n_FIX_CAR_TYRE(Thread *t, Val *a);
int n_FLASH_BLIP(Thread *t, Val *a);
int n_FLOOR(Thread *t, Val *a);
int n_FORCE_CHAR_TO_DROP_WEAPON(Thread *t, Val *a);
int n_FORCE_WEATHER(Thread *t, Val *a);
int n_FORCE_WEATHER_NOW(Thread *t, Val *a);
int n_FREEZE_CAR_POSITION(Thread *t, Val *a);
int n_FREEZE_CHAR_POSITION(Thread *t, Val *a);
int n_FREEZE_CHAR_POSITION_AND_DONT_LOAD_COLLISION(Thread *t, Val *a);
int n_FREEZE_OBJECT_POSITION(Thread *t, Val *a);
int n_GENERATE_RANDOM_FLOAT_IN_RANGE(Thread *t, Val *a);
int n_GENERATE_RANDOM_INT_IN_RANGE(Thread *t, Val *a);
int n_GET_AMMO_IN_CHAR_WEAPON(Thread *t, Val *a);
int n_GET_ANGLE_BETWEEN_2D_VECTORS(Thread *t, Val *a);
int n_GET_BITS_IN_RANGE(Thread *t, Val *a);
int n_GET_BLIP_COLOUR(Thread *t, Val *a);
int n_GET_CAM_POS(Thread *t, Val *a);
int n_GET_CAM_ROT(Thread *t, Val *a);
int n_GET_CAR_CHAR_IS_USING(Thread *t, Val *a);
int n_GET_CAR_COLOURS(Thread *t, Val *a);
int n_GET_CAR_COORDINATES(Thread *t, Val *a);
int n_GET_CAR_FORWARD_X(Thread *t, Val *a);
int n_GET_CAR_FORWARD_Y(Thread *t, Val *a);
int n_GET_CAR_HEADING(Thread *t, Val *a);
int n_GET_CAR_HEALTH(Thread *t, Val *a);
int n_GET_CAR_MODEL(Thread *t, Val *a);
int n_GET_CAR_PITCH(Thread *t, Val *a);
int n_GET_CAR_ROLL(Thread *t, Val *a);
int n_GET_CAR_SPEED(Thread *t, Val *a);
int n_GET_CAR_SPEED_VECTOR(Thread *t, Val *a);
int n_GET_CAR_UPRIGHT_VALUE(Thread *t, Val *a);
int n_GET_CHAR_ANIM_CURRENT_TIME(Thread *t, Val *a);
int n_GET_CHAR_ARMOUR(Thread *t, Val *a);
int n_GET_CHAR_COORDINATES(Thread *t, Val *a);
int n_GET_CHAR_DRAWABLE_VARIATION(Thread *t, Val *a);
int n_GET_CHAR_HEADING(Thread *t, Val *a);
int n_GET_CHAR_HEALTH(Thread *t, Val *a);
int n_GET_CHAR_IN_CAR_PASSENGER_SEAT(Thread *t, Val *a);
int n_GET_CHAR_LAST_DAMAGE_BONE(Thread *t, Val *a);
int n_GET_CHAR_MELEE_ACTION_FLAG0(Thread *t, Val *a);
int n_GET_CHAR_MODEL(Thread *t, Val *a);
int n_GET_CHAR_MONEY(Thread *t, Val *a);
int n_GET_CHAR_PROP_INDEX(Thread *t, Val *a);
int n_GET_CHAR_READY_TO_BE_EXECUTED(Thread *t, Val *a);
int n_GET_CHAR_SPEED(Thread *t, Val *a);
int n_GET_CHAR_TEXTURE_VARIATION(Thread *t, Val *a);
int n_GET_CHAR_VELOCITY(Thread *t, Val *a);
int n_GET_CHAR_WEAPON_IN_SLOT(Thread *t, Val *a);
int n_GET_CLOSEST_CAR_NODE(Thread *t, Val *a);
int n_GET_CLOSEST_CAR_NODE_WITH_HEADING(Thread *t, Val *a);
int n_GET_CLOSEST_CHAR(Thread *t, Val *a);
int n_GET_CLOSEST_MAJOR_CAR_NODE(Thread *t, Val *a);
int n_GET_CURRENT_BASIC_COP_MODEL(Thread *t, Val *a);
int n_GET_CURRENT_BASIC_POLICE_CAR_MODEL(Thread *t, Val *a);
int n_GET_CURRENT_CHAR_WEAPON(Thread *t, Val *a);
int n_GET_CURRENT_DATE(Thread *t, Val *a);
int n_GET_CURRENT_PLAYBACK_NUMBER_FOR_CAR(Thread *t, Val *a);
int n_GET_CURRENT_POLICE_CAR_MODEL(Thread *t, Val *a);
int n_GET_CURRENT_SCRIPTED_CONVERSATION_LINE(Thread *t, Val *a);
int n_GET_CURRENT_TAXI_CAR_MODEL(Thread *t, Val *a);
int n_GET_CUTSCENE_TIME(Thread *t, Val *a);
int n_GET_DEAD_CHAR_PICKUP_COORDS(Thread *t, Val *a);
int n_GET_DISTANCE_BETWEEN_COORDS_2D(Thread *t, Val *a);
int n_GET_DISTANCE_BETWEEN_COORDS_3D(Thread *t, Val *a);
int n_GET_DOOR_ANGLE_RATIO(Thread *t, Val *a);
int n_GET_DRIVER_OF_CAR(Thread *t, Val *a);
int n_GET_ENGINE_HEALTH(Thread *t, Val *a);
int n_GET_FRAME_TIME(Thread *t, Val *a);
int n_GET_GAME_TIMER(Thread *t, Val *a);
int n_GET_GAME_VIEWPORT_ID(Thread *t, Val *a);
int n_GET_GROUND_Z_FOR_3D_COORD(Thread *t, Val *a);
int n_GET_HASH_KEY(Thread *t, Val *a);
int n_GET_HEADING_FROM_VECTOR_2D(Thread *t, Val *a);
int n_GET_HOURS_OF_DAY(Thread *t, Val *a);
int n_GET_HUD_COLOUR(Thread *t, Val *a);
int n_GET_ID_OF_THIS_THREAD(Thread *t, Val *a);
int n_GET_INTERIOR_AT_COORDS(Thread *t, Val *a);
int n_GET_INTERIOR_FROM_CHAR(Thread *t, Val *a);
int n_GET_IS_WIDESCREEN(Thread *t, Val *a);
int n_GET_KEY_FOR_CHAR_IN_ROOM(Thread *t, Val *a);
int n_GET_LENGTH_OF_STRING_WITH_THIS_TEXT_LABEL(Thread *t, Val *a);
int n_GET_MAXIMUM_NUMBER_OF_PASSENGERS(Thread *t, Val *a);
int n_GET_MAX_WANTED_LEVEL(Thread *t, Val *a);
int n_GET_MODEL_DIMENSIONS(Thread *t, Val *a);
int n_GET_NTH_CLOSEST_CAR_NODE_WITH_HEADING(Thread *t, Val *a);
int n_GET_NTH_INTEGER_IN_STRING(Thread *t, Val *a);
int n_GET_NUMBER_OF_INSTANCES_OF_STREAMED_SCRIPT(Thread *t, Val *a);
int n_GET_NUMBER_OF_PASSENGERS(Thread *t, Val *a);
int n_GET_OBJECT_COORDINATES(Thread *t, Val *a);
int n_GET_OBJECT_HEADING(Thread *t, Val *a);
int n_GET_OBJECT_HEALTH(Thread *t, Val *a);
int n_GET_OBJECT_MODEL(Thread *t, Val *a);
int n_GET_OBJECT_PED_IS_HOLDING(Thread *t, Val *a);
int n_GET_OFFSET_FROM_CAR_IN_WORLD_COORDS(Thread *t, Val *a);
int n_GET_OFFSET_FROM_CHAR_IN_WORLD_COORDS(Thread *t, Val *a);
int n_GET_OFFSET_FROM_OBJECT_IN_WORLD_COORDS(Thread *t, Val *a);
int n_GET_PED_BONE_POSITION(Thread *t, Val *a);
int n_GET_PETROL_TANK_HEALTH(Thread *t, Val *a);
int n_GET_PLAYERS_LAST_CAR_NO_SAVE(Thread *t, Val *a);
int n_GET_PLAYER_CHAR(Thread *t, Val *a);
int n_GET_PLAYER_GROUP(Thread *t, Val *a);
int n_GET_PLAYER_ID(Thread *t, Val *a);
int n_GET_POSITION_OF_CAR_RECORDING_AT_TIME(Thread *t, Val *a);
int n_GET_RANDOM_CAR_IN_SPHERE_NO_SAVE(Thread *t, Val *a);
int n_GET_RANDOM_CAR_MODEL_IN_MEMORY(Thread *t, Val *a);
int n_GET_SAFE_PICKUP_COORDS(Thread *t, Val *a);
int n_GET_SAFE_POSITION_FOR_CHAR(Thread *t, Val *a);
int n_GET_SCRIPT_TASK_STATUS(Thread *t, Val *a);
int n_GET_SEQUENCE_PROGRESS(Thread *t, Val *a);
int n_GET_SOUND_ID(Thread *t, Val *a);
int n_GET_STRING_FROM_TEXT_FILE(Thread *t, Val *a);
int n_GET_STRING_WIDTH(Thread *t, Val *a);
int n_GET_STRING_WIDTH_WITH_NUMBER(Thread *t, Val *a);
int n_GET_STRING_WIDTH_WITH_STRING(Thread *t, Val *a);
int n_GET_TIME_OF_DAY(Thread *t, Val *a);
int n_GET_TIME_TIL_NEXT_STATION(Thread *t, Val *a);
int n_GET_TOTAL_DURATION_OF_CAR_RECORDING(Thread *t, Val *a);
int n_GET_TRAIN_CABOOSE(Thread *t, Val *a);
int n_GET_TRAIN_CARRIAGE(Thread *t, Val *a);
int n_GET_VEHICLE_DIRT_LEVEL(Thread *t, Val *a);
int n_GET_VEHICLE_QUATERNION(Thread *t, Val *a);
int n_GET_WATER_HEIGHT(Thread *t, Val *a);
int n_GET_WATER_HEIGHT_NO_WAVES(Thread *t, Val *a);
int n_GET_WEAPONTYPE_MODEL(Thread *t, Val *a);
int n_GIVE_DELAYED_WEAPON_TO_CHAR(Thread *t, Val *a);
int n_GIVE_WEAPON_TO_CHAR(Thread *t, Val *a);
int n_HAS_ADDITIONAL_TEXT_LOADED(Thread *t, Val *a);
int n_HAS_CAR_BEEN_DAMAGED_BY_CAR(Thread *t, Val *a);
int n_HAS_CAR_BEEN_DAMAGED_BY_CHAR(Thread *t, Val *a);
int n_HAS_CAR_BEEN_DAMAGED_BY_WEAPON(Thread *t, Val *a);
int n_HAS_CAR_RECORDING_BEEN_LOADED(Thread *t, Val *a);
int n_HAS_CHAR_ANIM_FINISHED(Thread *t, Val *a);
int n_HAS_CHAR_BEEN_DAMAGED_BY_CAR(Thread *t, Val *a);
int n_HAS_CHAR_BEEN_DAMAGED_BY_CHAR(Thread *t, Val *a);
int n_HAS_CHAR_BEEN_DAMAGED_BY_WEAPON(Thread *t, Val *a);
int n_HAS_CHAR_GOT_WEAPON(Thread *t, Val *a);
int n_HAS_CHAR_SPOTTED_CHAR(Thread *t, Val *a);
int n_HAS_CHAR_SPOTTED_CHAR_IN_FRONT(Thread *t, Val *a);
int n_HAS_CUTSCENE_FINISHED(Thread *t, Val *a);
int n_HAS_CUTSCENE_LOADED(Thread *t, Val *a);
int n_HAS_DEATHARREST_EXECUTED(Thread *t, Val *a);
int n_HAS_MODEL_LOADED(Thread *t, Val *a);
int n_HAS_PICKUP_BEEN_COLLECTED(Thread *t, Val *a);
int n_HAS_SCRIPT_LOADED(Thread *t, Val *a);
int n_HAS_THIS_ADDITIONAL_TEXT_LOADED(Thread *t, Val *a);
int n_HAVE_ANIMS_LOADED(Thread *t, Val *a);
int n_HIDE_CHAR_WEAPON_FOR_SCRIPTED_CUTSCENE(Thread *t, Val *a);
int n_INIT_CUTSCENE(Thread *t, Val *a);
int n_IS_ANY_CHAR_SHOOTING_IN_AREA(Thread *t, Val *a);
int n_IS_AREA_OCCUPIED(Thread *t, Val *a);
int n_IS_AUTO_AIMING_ON(Thread *t, Val *a);
int n_IS_BIT_SET(Thread *t, Val *a);
int n_IS_BULLET_IN_AREA(Thread *t, Val *a);
int n_IS_BULLET_IN_BOX(Thread *t, Val *a);
int n_IS_BUTTON_PRESSED(Thread *t, Val *a);
int n_IS_CAM_ACTIVE(Thread *t, Val *a);
int n_IS_CAM_INTERPOLATING(Thread *t, Val *a);
int n_IS_CAM_PROPAGATING(Thread *t, Val *a);
int n_IS_CAR_A_MISSION_CAR(Thread *t, Val *a);
int n_IS_CAR_DEAD(Thread *t, Val *a);
int n_IS_CAR_DOOR_DAMAGED(Thread *t, Val *a);
int n_IS_CAR_DOOR_FULLY_OPEN(Thread *t, Val *a);
int n_IS_CAR_IN_AREA_3D(Thread *t, Val *a);
int n_IS_CAR_IN_GARAGE_AREA(Thread *t, Val *a);
int n_IS_CAR_IN_WATER(Thread *t, Val *a);
int n_IS_CAR_MODEL(Thread *t, Val *a);
int n_IS_CAR_ON_FIRE(Thread *t, Val *a);
int n_IS_CAR_ON_SCREEN(Thread *t, Val *a);
int n_IS_CAR_PASSENGER_SEAT_FREE(Thread *t, Val *a);
int n_IS_CAR_SIREN_ON(Thread *t, Val *a);
int n_IS_CAR_STOPPED(Thread *t, Val *a);
int n_IS_CAR_TOUCHING_CAR(Thread *t, Val *a);
int n_IS_CAR_TYRE_BURST(Thread *t, Val *a);
int n_IS_CAR_UPRIGHT(Thread *t, Val *a);
int n_IS_CAR_UPSIDEDOWN(Thread *t, Val *a);
int n_IS_CHAR_ARMED(Thread *t, Val *a);
int n_IS_CHAR_DEAD(Thread *t, Val *a);
int n_IS_CHAR_DUCKING(Thread *t, Val *a);
int n_IS_CHAR_FACING_CHAR(Thread *t, Val *a);
int n_IS_CHAR_FATALLY_INJURED(Thread *t, Val *a);
int n_IS_CHAR_GETTING_IN_TO_A_CAR(Thread *t, Val *a);
int n_IS_CHAR_HEALTH_GREATER(Thread *t, Val *a);
int n_IS_CHAR_INJURED(Thread *t, Val *a);
int n_IS_CHAR_IN_AIR(Thread *t, Val *a);
int n_IS_CHAR_IN_ANGLED_AREA_2D(Thread *t, Val *a);
int n_IS_CHAR_IN_ANGLED_AREA_3D(Thread *t, Val *a);
int n_IS_CHAR_IN_ANY_CAR(Thread *t, Val *a);
int n_IS_CHAR_IN_ANY_HELI(Thread *t, Val *a);
int n_IS_CHAR_IN_ANY_POLICE_VEHICLE(Thread *t, Val *a);
int n_IS_CHAR_IN_AREA_2D(Thread *t, Val *a);
int n_IS_CHAR_IN_AREA_3D(Thread *t, Val *a);
int n_IS_CHAR_IN_CAR(Thread *t, Val *a);
int n_IS_CHAR_IN_FLYING_VEHICLE(Thread *t, Val *a);
int n_IS_CHAR_IN_MELEE_COMBAT(Thread *t, Val *a);
int n_IS_CHAR_IN_MODEL(Thread *t, Val *a);
int n_IS_CHAR_IN_TAXI(Thread *t, Val *a);
int n_IS_CHAR_IN_WATER(Thread *t, Val *a);
int n_IS_CHAR_MALE(Thread *t, Val *a);
int n_IS_CHAR_MODEL(Thread *t, Val *a);
int n_IS_CHAR_ON_ANY_BIKE(Thread *t, Val *a);
int n_IS_CHAR_ON_FIRE(Thread *t, Val *a);
int n_IS_CHAR_ON_FOOT(Thread *t, Val *a);
int n_IS_CHAR_ON_SCREEN(Thread *t, Val *a);
int n_IS_CHAR_PLAYING_ANIM(Thread *t, Val *a);
int n_IS_CHAR_RESPONDING_TO_EVENT(Thread *t, Val *a);
int n_IS_CHAR_SHOOTING(Thread *t, Val *a);
int n_IS_CHAR_SHOOTING_IN_AREA(Thread *t, Val *a);
int n_IS_CHAR_SITTING_IDLE(Thread *t, Val *a);
int n_IS_CHAR_SITTING_IN_ANY_CAR(Thread *t, Val *a);
int n_IS_CHAR_SITTING_IN_CAR(Thread *t, Val *a);
int n_IS_CHAR_STOPPED(Thread *t, Val *a);
int n_IS_CHAR_TOUCHING_CHAR(Thread *t, Val *a);
int n_IS_CHAR_TOUCHING_OBJECT(Thread *t, Val *a);
int n_IS_CHAR_TOUCHING_VEHICLE(Thread *t, Val *a);
int n_IS_CLOSEST_OBJECT_OF_TYPE_SMASHED_OR_DAMAGED(Thread *t, Val *a);
int n_IS_CONTROL_JUST_PRESSED(Thread *t, Val *a);
int n_IS_CONTROL_PRESSED(Thread *t, Val *a);
int n_IS_EXPLOSION_IN_AREA(Thread *t, Val *a);
int n_IS_GARAGE_CLOSED(Thread *t, Val *a);
int n_IS_GARAGE_OPEN(Thread *t, Val *a);
int n_IS_GROUP_MEMBER(Thread *t, Val *a);
int n_IS_HELP_MESSAGE_BEING_DISPLAYED(Thread *t, Val *a);
int n_IS_INTERIOR_SCENE(Thread *t, Val *a);
int n_IS_MESSAGE_BEING_DISPLAYED(Thread *t, Val *a);
int n_IS_MISSION_COMPLETE_PLAYING(Thread *t, Val *a);
int n_IS_MOBILE_PHONE_CALL_ONGOING(Thread *t, Val *a);
int n_IS_NON_FRAG_OBJECT_SMASHED(Thread *t, Val *a);
int n_IS_OBJECT_ATTACHED(Thread *t, Val *a);
int n_IS_OBJECT_ON_SCREEN(Thread *t, Val *a);
int n_IS_PED_ATTACHED_TO_ANY_CAR(Thread *t, Val *a);
int n_IS_PED_DOING_DRIVEBY(Thread *t, Val *a);
int n_IS_PED_FLEEING(Thread *t, Val *a);
int n_IS_PED_HOLDING_AN_OBJECT(Thread *t, Val *a);
int n_IS_PED_IN_COMBAT(Thread *t, Val *a);
int n_IS_PED_IN_COVER(Thread *t, Val *a);
int n_IS_PED_LOOKING_AT_PED(Thread *t, Val *a);
int n_IS_PED_RAGDOLL(Thread *t, Val *a);
int n_IS_PED_RETREATING(Thread *t, Val *a);
int n_IS_PLAYBACK_GOING_ON_FOR_CAR(Thread *t, Val *a);
int n_IS_PLAYER_CONTROL_ON(Thread *t, Val *a);
int n_IS_PLAYER_FREE_AIMING_AT_CHAR(Thread *t, Val *a);
int n_IS_PLAYER_FREE_FOR_AMBIENT_TASK(Thread *t, Val *a);
int n_IS_PLAYER_PLAYING(Thread *t, Val *a);
int n_IS_PLAYER_PRESSING_HORN(Thread *t, Val *a);
int n_IS_PLAYER_READY_FOR_CUTSCENE(Thread *t, Val *a);
int n_IS_PLAYER_SCRIPT_CONTROL_ON(Thread *t, Val *a);
int n_IS_PLAYER_TARGETTING_CHAR(Thread *t, Val *a);
int n_IS_PLAYER_TARGETTING_OBJECT(Thread *t, Val *a);
int n_IS_POINT_OBSCURED_BY_A_MISSION_ENTITY(Thread *t, Val *a);
int n_IS_SCREEN_FADED_IN(Thread *t, Val *a);
int n_IS_SCREEN_FADED_OUT(Thread *t, Val *a);
int n_IS_SCREEN_FADING(Thread *t, Val *a);
int n_IS_SCREEN_FADING_IN(Thread *t, Val *a);
int n_IS_SCREEN_FADING_OUT(Thread *t, Val *a);
int n_IS_SCRIPTED_CONVERSATION_ONGOING(Thread *t, Val *a);
int n_IS_SCRIPTED_SPEECH_PLAYING(Thread *t, Val *a);
int n_IS_SNIPER_BULLET_IN_AREA(Thread *t, Val *a);
int n_IS_SPECIFIC_CAM_INTERPOLATING(Thread *t, Val *a);
int n_IS_STREAMING_ADDITIONAL_TEXT(Thread *t, Val *a);
int n_IS_STRING_NULL(Thread *t, Val *a);
int n_IS_THIS_HELP_MESSAGE_BEING_DISPLAYED(Thread *t, Val *a);
int n_IS_THIS_MODEL_A_BIKE(Thread *t, Val *a);
int n_IS_THIS_MODEL_A_CAR(Thread *t, Val *a);
int n_IS_THIS_MODEL_A_HELI(Thread *t, Val *a);
int n_IS_THIS_MODEL_A_PED(Thread *t, Val *a);
int n_IS_THIS_MODEL_A_TRAIN(Thread *t, Val *a);
int n_IS_THIS_MODEL_A_VEHICLE(Thread *t, Val *a);
int n_IS_THIS_PRINT_BEING_DISPLAYED(Thread *t, Val *a);
int n_IS_THREAD_ACTIVE(Thread *t, Val *a);
int n_IS_USING_CONTROLLER(Thread *t, Val *a);
int n_IS_VEH_DRIVEABLE(Thread *t, Val *a);
int n_IS_VEH_WINDOW_INTACT(Thread *t, Val *a);
int n_IS_WANTED_LEVEL_GREATER(Thread *t, Val *a);
int n_IS_XBOX360_VERSION(Thread *t, Val *a);
int n_LOAD_ADDITIONAL_TEXT(Thread *t, Val *a);
int n_LOAD_ALL_PATH_NODES(Thread *t, Val *a);
int n_LOCATE_CAR_2D(Thread *t, Val *a);
int n_LOCATE_CAR_3D(Thread *t, Val *a);
int n_LOCATE_CHAR_ANY_MEANS_2D(Thread *t, Val *a);
int n_LOCATE_CHAR_ANY_MEANS_3D(Thread *t, Val *a);
int n_LOCATE_CHAR_ANY_MEANS_CAR_2D(Thread *t, Val *a);
int n_LOCATE_CHAR_ANY_MEANS_CAR_3D(Thread *t, Val *a);
int n_LOCATE_CHAR_ANY_MEANS_CHAR_2D(Thread *t, Val *a);
int n_LOCATE_CHAR_ANY_MEANS_CHAR_3D(Thread *t, Val *a);
int n_LOCATE_CHAR_ANY_MEANS_OBJECT_3D(Thread *t, Val *a);
int n_LOCATE_CHAR_IN_CAR_2D(Thread *t, Val *a);
int n_LOCATE_CHAR_IN_CAR_3D(Thread *t, Val *a);
int n_LOCATE_CHAR_IN_CAR_CAR_3D(Thread *t, Val *a);
int n_LOCATE_CHAR_IN_CAR_CHAR_2D(Thread *t, Val *a);
int n_LOCATE_CHAR_ON_FOOT_2D(Thread *t, Val *a);
int n_LOCATE_CHAR_ON_FOOT_3D(Thread *t, Val *a);
int n_LOCATE_CHAR_ON_FOOT_CAR_2D(Thread *t, Val *a);
int n_LOCATE_CHAR_ON_FOOT_CAR_3D(Thread *t, Val *a);
int n_LOCATE_CHAR_ON_FOOT_CHAR_3D(Thread *t, Val *a);
int n_LOCATE_OBJECT_3D(Thread *t, Val *a);
int n_LOCK_CAR_DOORS(Thread *t, Val *a);
int n_MARK_CAR_AS_NO_LONGER_NEEDED(Thread *t, Val *a);
int n_MARK_CHAR_AS_NO_LONGER_NEEDED(Thread *t, Val *a);
int n_MARK_MISSION_TRAINS_AS_NO_LONGER_NEEDED(Thread *t, Val *a);
int n_MARK_MISSION_TRAIN_AS_NO_LONGER_NEEDED(Thread *t, Val *a);
int n_MARK_MODEL_AS_NO_LONGER_NEEDED(Thread *t, Val *a);
int n_MARK_OBJECT_AS_NO_LONGER_NEEDED(Thread *t, Val *a);
int n_NEW_MOBILE_PHONE_CALL(Thread *t, Val *a);
int n_NEW_SCRIPTED_CONVERSATION(Thread *t, Val *a);
int n_OPEN_CAR_DOOR(Thread *t, Val *a);
int n_OPEN_GARAGE(Thread *t, Val *a);
int n_OPEN_SEQUENCE_TASK(Thread *t, Val *a);
int n_PAUSE_SCRIPTED_CONVERSATION(Thread *t, Val *a);
int n_PLAYER_HAS_GREYED_OUT_STARS(Thread *t, Val *a);
int n_PLAYSTATS_MISSION_CANCELLED(Thread *t, Val *a);
int n_PLAYSTATS_MISSION_FAILED(Thread *t, Val *a);
int n_PLAYSTATS_MISSION_PASSED(Thread *t, Val *a);
int n_PLAY_AUDIO_EVENT(Thread *t, Val *a);
int n_PLAY_SOUND_FRONTEND(Thread *t, Val *a);
int n_POINT_CAM_AT_COORD(Thread *t, Val *a);
int n_POINT_CAM_AT_PED(Thread *t, Val *a);
int n_POINT_CAM_AT_VEHICLE(Thread *t, Val *a);
int n_POP_CAR_BOOT(Thread *t, Val *a);
int n_PRINT(Thread *t, Val *a);
int n_PRINT_BIG(Thread *t, Val *a);
int n_PRINT_HELP(Thread *t, Val *a);
int n_PRINT_HELP_FOREVER(Thread *t, Val *a);
int n_PRINT_NOW(Thread *t, Val *a);
int n_PRINT_WITH_NUMBER_NOW(Thread *t, Val *a);
int n_REGISTER_MISSION_PASSED(Thread *t, Val *a);
int n_REMOVE_ALL_CHAR_WEAPONS(Thread *t, Val *a);
int n_REMOVE_BLIP(Thread *t, Val *a);
int n_REMOVE_CAR_RECORDING(Thread *t, Val *a);
int n_REMOVE_CAR_WINDOW(Thread *t, Val *a);
int n_REMOVE_CHAR_ELEGANTLY(Thread *t, Val *a);
int n_REMOVE_CHAR_FROM_GROUP(Thread *t, Val *a);
int n_REMOVE_PICKUP(Thread *t, Val *a);
int n_REQUEST_ADDITIONAL_TEXT(Thread *t, Val *a);
int n_REQUEST_ANIMS(Thread *t, Val *a);
int n_REQUEST_CAR_RECORDING(Thread *t, Val *a);
int n_REQUEST_MISSION_AUDIO_BANK(Thread *t, Val *a);
int n_REQUEST_MODEL(Thread *t, Val *a);
int n_REQUEST_SCRIPT(Thread *t, Val *a);
int n_RESTART_SCRIPTED_CONVERSATION(Thread *t, Val *a);
int n_ROUND(Thread *t, Val *a);
int n_SAY_AMBIENT_SPEECH(Thread *t, Val *a);
int n_SAY_AMBIENT_SPEECH_WITH_VOICE(Thread *t, Val *a);
int n_SCRIPT_ASSERT(Thread *t, Val *a);
int n_SECUROM_SPOT_CHECK1(Thread *t, Val *a);
int n_SECUROM_SPOT_CHECK2(Thread *t, Val *a);
int n_SECUROM_SPOT_CHECK3(Thread *t, Val *a);
int n_SECUROM_SPOT_CHECK4(Thread *t, Val *a);
int n_SETTIMERA(Thread *t, Val *a);
int n_SETTIMERB(Thread *t, Val *a);
int n_SET_ALL_CAR_GENERATORS_BACK_TO_ACTIVE(Thread *t, Val *a);
int n_SET_ALL_RANDOM_PEDS_FLEE(Thread *t, Val *a);
int n_SET_BIT(Thread *t, Val *a);
int n_SET_BITS_IN_RANGE(Thread *t, Val *a);
int n_SET_BLIP_AS_FRIENDLY(Thread *t, Val *a);
int n_SET_BLOCKING_OF_NON_TEMPORARY_EVENTS(Thread *t, Val *a);
int n_SET_CAM_ACTIVE(Thread *t, Val *a);
int n_SET_CAM_ATTACH_OFFSET(Thread *t, Val *a);
int n_SET_CAM_BEHIND_PED(Thread *t, Val *a);
int n_SET_CAM_FOV(Thread *t, Val *a);
int n_SET_CAM_INTERP_STYLE_CORE(Thread *t, Val *a);
int n_SET_CAM_POINT_OFFSET(Thread *t, Val *a);
int n_SET_CAM_POS(Thread *t, Val *a);
int n_SET_CAM_PROPAGATE(Thread *t, Val *a);
int n_SET_CAM_ROT(Thread *t, Val *a);
int n_SET_CAM_SPLINE_DURATION(Thread *t, Val *a);
int n_SET_CAN_BURST_CAR_TYRES(Thread *t, Val *a);
int n_SET_CAR_AS_MISSION_CAR(Thread *t, Val *a);
int n_SET_CAR_CAN_BE_DAMAGED(Thread *t, Val *a);
int n_SET_CAR_COLOUR_COMBINATION(Thread *t, Val *a);
int n_SET_CAR_COORDINATES(Thread *t, Val *a);
int n_SET_CAR_COORDINATES_NO_OFFSET(Thread *t, Val *a);
int n_SET_CAR_DENSITY_MULTIPLIER(Thread *t, Val *a);
int n_SET_CAR_FORWARD_SPEED(Thread *t, Val *a);
int n_SET_CAR_GENERATORS_ACTIVE_IN_AREA(Thread *t, Val *a);
int n_SET_CAR_HEADING(Thread *t, Val *a);
int n_SET_CAR_HEALTH(Thread *t, Val *a);
int n_SET_CAR_ON_GROUND_PROPERLY(Thread *t, Val *a);
int n_SET_CAR_PROOFS(Thread *t, Val *a);
int n_SET_CHAR_ACCURACY(Thread *t, Val *a);
int n_SET_CHAR_AMMO(Thread *t, Val *a);
int n_SET_CHAR_ANIM_CURRENT_TIME(Thread *t, Val *a);
int n_SET_CHAR_AS_ENEMY(Thread *t, Val *a);
int n_SET_CHAR_AS_MISSION_CHAR(Thread *t, Val *a);
int n_SET_CHAR_CANT_BE_DRAGGED_OUT(Thread *t, Val *a);
int n_SET_CHAR_COLLISION(Thread *t, Val *a);
int n_SET_CHAR_COORDINATES(Thread *t, Val *a);
int n_SET_CHAR_COORDINATES_NO_OFFSET(Thread *t, Val *a);
int n_SET_CHAR_DUCKING(Thread *t, Val *a);
int n_SET_CHAR_HEADING(Thread *t, Val *a);
int n_SET_CHAR_HEALTH(Thread *t, Val *a);
int n_SET_CHAR_INVINCIBLE(Thread *t, Val *a);
int n_SET_CHAR_MAX_HEALTH(Thread *t, Val *a);
int n_SET_CHAR_MELEE_ACTION_FLAG0(Thread *t, Val *a);
int n_SET_CHAR_MOVE_ANIM_SPEED_MULTIPLIER(Thread *t, Val *a);
int n_SET_CHAR_NEVER_TARGETTED(Thread *t, Val *a);
int n_SET_CHAR_ONLY_DAMAGED_BY_PLAYER(Thread *t, Val *a);
int n_SET_CHAR_PROOFS(Thread *t, Val *a);
int n_SET_CHAR_READY_TO_BE_EXECUTED(Thread *t, Val *a);
int n_SET_CHAR_RELATIONSHIP(Thread *t, Val *a);
int n_SET_CHAR_RELATIONSHIP_GROUP(Thread *t, Val *a);
int n_SET_CHAR_SUFFERS_CRITICAL_HITS(Thread *t, Val *a);
int n_SET_CHAR_VISIBLE(Thread *t, Val *a);
int n_SET_CHAR_WILL_LEAVE_CAR_IN_COMBAT(Thread *t, Val *a);
int n_SET_CREATE_RANDOM_COPS(Thread *t, Val *a);
int n_SET_CURRENT_CHAR_WEAPON(Thread *t, Val *a);
int n_SET_DRIVE_TASK_CRUISE_SPEED(Thread *t, Val *a);
int n_SET_ENGINE_HEALTH(Thread *t, Val *a);
int n_SET_GAME_CAM_HEADING(Thread *t, Val *a);
int n_SET_GAME_CAM_PITCH(Thread *t, Val *a);
int n_SET_GROUP_MEMBER(Thread *t, Val *a);
int n_SET_HELI_BLADES_FULL_SPEED(Thread *t, Val *a);
int n_SET_INSTANT_WIDESCREEN_BORDERS(Thread *t, Val *a);
int n_SET_MAX_WANTED_LEVEL(Thread *t, Val *a);
int n_SET_MISSION_FLAG(Thread *t, Val *a);
int n_SET_MISSION_TRAIN_COORDINATES(Thread *t, Val *a);
int n_SET_OBJECT_COLLISION(Thread *t, Val *a);
int n_SET_OBJECT_COORDINATES(Thread *t, Val *a);
int n_SET_OBJECT_HEADING(Thread *t, Val *a);
int n_SET_OBJECT_HEALTH(Thread *t, Val *a);
int n_SET_OBJECT_ROTATION(Thread *t, Val *a);
int n_SET_OBJECT_VISIBLE(Thread *t, Val *a);
int n_SET_PARKED_CAR_DENSITY_MULTIPLIER(Thread *t, Val *a);
int n_SET_PED_DENSITY_MULTIPLIER(Thread *t, Val *a);
int n_SET_PED_DIES_WHEN_INJURED(Thread *t, Val *a);
int n_SET_PED_NON_CREATION_AREA(Thread *t, Val *a);
int n_SET_PLAYBACK_SPEED(Thread *t, Val *a);
int n_SET_PLAYER_CONTROL(Thread *t, Val *a);
int n_SET_PLAYER_CONTROL_ADVANCED(Thread *t, Val *a);
int n_SET_PLAYER_INVINCIBLE(Thread *t, Val *a);
int n_SET_RANDOM_CAR_DENSITY_MULTIPLIER(Thread *t, Val *a);
int n_SET_RELATIONSHIP(Thread *t, Val *a);
int n_SET_ROMANS_MOOD(Thread *t, Val *a);
int n_SET_ROUTE(Thread *t, Val *a);
int n_SET_SEQUENCE_TO_REPEAT(Thread *t, Val *a);
int n_SET_TEXT_CENTRE(Thread *t, Val *a);
int n_SET_TEXT_COLOUR(Thread *t, Val *a);
int n_SET_TEXT_RIGHT_JUSTIFY(Thread *t, Val *a);
int n_SET_TEXT_SCALE(Thread *t, Val *a);
int n_SET_TIME_OF_DAY(Thread *t, Val *a);
int n_SET_TIME_SCALE(Thread *t, Val *a);
int n_SET_TRAIN_CRUISE_SPEED(Thread *t, Val *a);
int n_SET_TRAIN_FORCED_TO_SLOW_DOWN(Thread *t, Val *a);
int n_SET_TRAIN_IS_STOPPED_AT_STATION(Thread *t, Val *a);
int n_SET_TRAIN_SPEED(Thread *t, Val *a);
int n_SET_TRAIN_STOPS_FOR_STATIONS(Thread *t, Val *a);
int n_SET_VEHICLE_DIRT_LEVEL(Thread *t, Val *a);
int n_SET_VEHICLE_QUATERNION(Thread *t, Val *a);
int n_SET_WANTED_MULTIPLIER(Thread *t, Val *a);
int n_SET_WIDESCREEN_BORDERS(Thread *t, Val *a);
int n_SHUT_CAR_DOOR(Thread *t, Val *a);
int n_SIN(Thread *t, Val *a);
int n_SKIP_TIME_IN_PLAYBACK_RECORDED_CAR(Thread *t, Val *a);
int n_SKIP_TO_END_AND_STOP_PLAYBACK_RECORDED_CAR(Thread *t, Val *a);
int n_SLIDE_OBJECT(Thread *t, Val *a);
int n_SMASH_GLASS_ON_OBJECT(Thread *t, Val *a);
int n_SOUND_CAR_HORN(Thread *t, Val *a);
int n_SQRT(Thread *t, Val *a);
int n_START_CUTSCENE(Thread *t, Val *a);
int n_START_CUTSCENE_NOW(Thread *t, Val *a);
int n_START_MOBILE_PHONE_CALL(Thread *t, Val *a);
int n_START_NEW_SCRIPT(Thread *t, Val *a);
int n_START_NEW_SCRIPT_WITH_ARGS(Thread *t, Val *a);
int n_START_PLAYBACK_RECORDED_CAR(Thread *t, Val *a);
int n_START_PLAYBACK_RECORDED_CAR_USING_AI(Thread *t, Val *a);
int n_START_SCRIPT_CONVERSATION(Thread *t, Val *a);
int n_STOP_PLAYBACK_RECORDED_CAR(Thread *t, Val *a);
int n_STORE_CAR_CHAR_IS_IN_NO_SAVE(Thread *t, Val *a);
int n_STORE_SCORE(Thread *t, Val *a);
int n_STREAM_CUTSCENE(Thread *t, Val *a);
int n_SWITCH_CAR_SIREN(Thread *t, Val *a);
int n_SWITCH_PED_PATHS_OFF(Thread *t, Val *a);
int n_SWITCH_PED_PATHS_ON(Thread *t, Val *a);
int n_SWITCH_PED_ROADS_BACK_TO_ORIGINAL(Thread *t, Val *a);
int n_SWITCH_PED_TO_ANIMATED(Thread *t, Val *a);
int n_SWITCH_PED_TO_RAGDOLL(Thread *t, Val *a);
int n_SWITCH_PED_TO_RAGDOLL_WITH_FALL(Thread *t, Val *a);
int n_SWITCH_ROADS_BACK_TO_ORIGINAL(Thread *t, Val *a);
int n_SWITCH_ROADS_OFF(Thread *t, Val *a);
int n_SWITCH_ROADS_ON(Thread *t, Val *a);
int n_TASK_ACHIEVE_HEADING(Thread *t, Val *a);
int n_TASK_AIM_GUN_AT_CHAR(Thread *t, Val *a);
int n_TASK_AIM_GUN_AT_COORD(Thread *t, Val *a);
int n_TASK_CAR_DRIVE_TO_COORD(Thread *t, Val *a);
int n_TASK_CAR_DRIVE_WANDER(Thread *t, Val *a);
int n_TASK_CAR_MISSION(Thread *t, Val *a);
int n_TASK_CAR_MISSION_PED_TARGET(Thread *t, Val *a);
int n_TASK_CAR_TEMP_ACTION(Thread *t, Val *a);
int n_TASK_CHAR_SLIDE_TO_COORD(Thread *t, Val *a);
int n_TASK_CHAR_SLIDE_TO_COORD_AND_PLAY_ANIM(Thread *t, Val *a);
int n_TASK_CHAR_SLIDE_TO_COORD_HDG_RATE(Thread *t, Val *a);
int n_TASK_CHAT_WITH_CHAR(Thread *t, Val *a);
int n_TASK_CLEAR_LOOK_AT(Thread *t, Val *a);
int n_TASK_CLIMB(Thread *t, Val *a);
int n_TASK_COMBAT(Thread *t, Val *a);
int n_TASK_COMBAT_HATED_TARGETS_AROUND_CHAR(Thread *t, Val *a);
int n_TASK_COWER(Thread *t, Val *a);
int n_TASK_DIE(Thread *t, Val *a);
int n_TASK_DRIVE_BY(Thread *t, Val *a);
int n_TASK_DRIVE_POINT_ROUTE(Thread *t, Val *a);
int n_TASK_DRIVE_POINT_ROUTE_ADVANCED(Thread *t, Val *a);
int n_TASK_DUCK(Thread *t, Val *a);
int n_TASK_ENTER_CAR_AS_DRIVER(Thread *t, Val *a);
int n_TASK_ENTER_CAR_AS_PASSENGER(Thread *t, Val *a);
int n_TASK_EVERYONE_LEAVE_CAR(Thread *t, Val *a);
int n_TASK_EXTEND_ROUTE(Thread *t, Val *a);
int n_TASK_FLEE_CHAR_ANY_MEANS(Thread *t, Val *a);
int n_TASK_FLUSH_ROUTE(Thread *t, Val *a);
int n_TASK_FOLLOW_NAV_MESH_AND_SLIDE_TO_COORD(Thread *t, Val *a);
int n_TASK_FOLLOW_NAV_MESH_TO_COORD(Thread *t, Val *a);
int n_TASK_FOLLOW_NAV_MESH_TO_COORD_NO_STOP(Thread *t, Val *a);
int n_TASK_FOLLOW_POINT_ROUTE(Thread *t, Val *a);
int n_TASK_GO_STRAIGHT_TO_COORD(Thread *t, Val *a);
int n_TASK_GO_STRAIGHT_TO_COORD_RELATIVE_TO_CAR(Thread *t, Val *a);
int n_TASK_GO_TO_CHAR(Thread *t, Val *a);
int n_TASK_GO_TO_COORD_WHILE_AIMING(Thread *t, Val *a);
int n_TASK_GO_TO_COORD_WHILE_SHOOTING(Thread *t, Val *a);
int n_TASK_GUARD_ASSIGNED_DEFENSIVE_AREA(Thread *t, Val *a);
int n_TASK_GUARD_CURRENT_POSITION(Thread *t, Val *a);
int n_TASK_GUARD_SPHERE_DEFENSIVE_AREA(Thread *t, Val *a);
int n_TASK_HANDS_UP(Thread *t, Val *a);
int n_TASK_HELI_MISSION(Thread *t, Val *a);
int n_TASK_JUMP(Thread *t, Val *a);
int n_TASK_LEAVE_ANY_CAR(Thread *t, Val *a);
int n_TASK_LEAVE_CAR(Thread *t, Val *a);
int n_TASK_LEAVE_CAR_DONT_CLOSE_DOOR(Thread *t, Val *a);
int n_TASK_LEAVE_CAR_IMMEDIATELY(Thread *t, Val *a);
int n_TASK_LOOK_AT_CHAR(Thread *t, Val *a);
int n_TASK_LOOK_AT_COORD(Thread *t, Val *a);
int n_TASK_LOOK_AT_OBJECT(Thread *t, Val *a);
int n_TASK_LOOK_AT_VEHICLE(Thread *t, Val *a);
int n_TASK_PAUSE(Thread *t, Val *a);
int n_TASK_PERFORM_SEQUENCE(Thread *t, Val *a);
int n_TASK_PLAY_ANIM(Thread *t, Val *a);
int n_TASK_PLAY_ANIM_NON_INTERRUPTABLE(Thread *t, Val *a);
int n_TASK_PLAY_ANIM_SECONDARY_IN_CAR(Thread *t, Val *a);
int n_TASK_PLAY_ANIM_SECONDARY_UPPER_BODY(Thread *t, Val *a);
int n_TASK_PLAY_ANIM_UPPER_BODY(Thread *t, Val *a);
int n_TASK_PLAY_ANIM_WITH_ADVANCED_FLAGS(Thread *t, Val *a);
int n_TASK_PLAY_ANIM_WITH_FLAGS(Thread *t, Val *a);
int n_TASK_PUT_CHAR_DIRECTLY_INTO_COVER(Thread *t, Val *a);
int n_TASK_SEEK_COVER_FROM_PED(Thread *t, Val *a);
int n_TASK_SEEK_COVER_FROM_POS(Thread *t, Val *a);
int n_TASK_SEEK_COVER_TO_COORDS(Thread *t, Val *a);
int n_TASK_SEEK_COVER_TO_COVER_POINT(Thread *t, Val *a);
int n_TASK_SHOOT_AT_CHAR(Thread *t, Val *a);
int n_TASK_SHOOT_AT_COORD(Thread *t, Val *a);
int n_TASK_SHUFFLE_TO_NEXT_CAR_SEAT(Thread *t, Val *a);
int n_TASK_SIT_DOWN(Thread *t, Val *a);
int n_TASK_SIT_DOWN_INSTANTLY(Thread *t, Val *a);
int n_TASK_SIT_DOWN_ON_NEAREST_OBJECT(Thread *t, Val *a);
int n_TASK_SIT_DOWN_ON_SEAT(Thread *t, Val *a);
int n_TASK_SMART_FLEE_CHAR(Thread *t, Val *a);
int n_TASK_SMART_FLEE_POINT(Thread *t, Val *a);
int n_TASK_STAND_GUARD(Thread *t, Val *a);
int n_TASK_STAND_STILL(Thread *t, Val *a);
int n_TASK_START_SCENARIO_IN_PLACE(Thread *t, Val *a);
int n_TASK_SWAP_WEAPON(Thread *t, Val *a);
int n_TASK_TOGGLE_DUCK(Thread *t, Val *a);
int n_TASK_TURN_CHAR_TO_FACE_CHAR(Thread *t, Val *a);
int n_TASK_TURN_CHAR_TO_FACE_COORD(Thread *t, Val *a);
int n_TASK_USE_MOBILE_PHONE(Thread *t, Val *a);
int n_TASK_USE_MOBILE_PHONE_TIMED(Thread *t, Val *a);
int n_TASK_USE_NEAREST_SCENARIO_TO_POS(Thread *t, Val *a);
int n_TASK_USE_NEAREST_SCENARIO_TO_POS_WARP(Thread *t, Val *a);
int n_TASK_WANDER_STANDARD(Thread *t, Val *a);
int n_TASK_WARP_CHAR_INTO_CAR_AS_DRIVER(Thread *t, Val *a);
int n_TASK_WARP_CHAR_INTO_CAR_AS_PASSENGER(Thread *t, Val *a);
int n_TERMINATE_THIS_SCRIPT(Thread *t, Val *a);
int n_TIMERA(Thread *t, Val *a);
int n_TIMERB(Thread *t, Val *a);
int n_TIMESTEP(Thread *t, Val *a);
int n_TO_FLOAT(Thread *t, Val *a);
int n_TRAIN_LEAVE_STATION(Thread *t, Val *a);
int n_TRIGGER_MISSION_COMPLETE_AUDIO(Thread *t, Val *a);
int n_TURN_CAR_TO_FACE_COORD(Thread *t, Val *a);
int n_UNPOINT_CAM(Thread *t, Val *a);
int n_USING_STANDARD_CONTROLS(Thread *t, Val *a);
int n_VDIST(Thread *t, Val *a);
int n_VDIST2(Thread *t, Val *a);
int n_VMAG(Thread *t, Val *a);
int n_VMAG2(Thread *t, Val *a);
int n_WAIT(Thread *t, Val *a);
int n_WARP_CHAR_FROM_CAR_TO_CAR(Thread *t, Val *a);
int n_WARP_CHAR_FROM_CAR_TO_COORD(Thread *t, Val *a);
int n_WARP_CHAR_INTO_CAR(Thread *t, Val *a);
int n_WARP_CHAR_INTO_CAR_AS_PASSENGER(Thread *t, Val *a);
int n_WAS_CUTSCENE_SKIPPED(Thread *t, Val *a);
int n_nothing(Thread *t, Val *a);
const NativeDef nativeTable[] = {
{0x005868e2, n_IS_CAR_IN_GARAGE_AREA},
{0x008a2256, n_SWITCH_PED_PATHS_OFF},
{0x00fa0e33, n_MARK_MODEL_AS_NO_LONGER_NEEDED},
{0x010c7044, n_SET_PARKED_CAR_DENSITY_MULTIPLIER},
{0x011d360d, n_TASK_SHUFFLE_TO_NEXT_CAR_SEAT},
{0x016c1b04, n_CLOSE_SEQUENCE_TASK},
{0x01795753, n_TASK_GUARD_SPHERE_DEFENSIVE_AREA},
{0x019a0068, n_CREATE_MONEY_PICKUP},
{0x01f8116c, n_nothing},
{0x020106d6, n_IS_PED_IN_COMBAT},
{0x02033258, n_nothing},
{0x022b2da9, n_GET_GAME_TIMER},
{0x024859b5, n_SOUND_CAR_HORN},
{0x02534709, n_TASK_PLAY_ANIM_UPPER_BODY},
{0x0273134e, n_nothing},
{0x028227f7, n_GET_INTERIOR_FROM_CHAR},
{0x02a235d0, n_CAN_PLAYER_START_MISSION},
{0x02a57428, n_SET_VEHICLE_DIRT_LEVEL},
{0x02c069e5, n_SET_TEXT_SCALE},
{0x02e93a3e, n_SET_TRAIN_CRUISE_SPEED},
{0x03102fee, n_nothing},
{0x032f24cb, n_nothing},
{0x0348074b, n_nothing},
{0x0365042f, n_nothing},
{0x038a7526, n_REMOVE_CAR_WINDOW},
{0x03b37165, n_GET_POSITION_OF_CAR_RECORDING_AT_TIME},
{0x03d16145, n_IS_CAR_MODEL},
{0x03d916e4, n_SET_RELATIONSHIP},
{0x03e90416, n_GIVE_WEAPON_TO_CHAR},
{0x03fb6ded, n_IS_CHAR_TOUCHING_CHAR},
{0x041d045b, n_REQUEST_CAR_RECORDING},
{0x0437222b, n_LOCATE_CHAR_ANY_MEANS_3D},
{0x046a4720, n_IS_CHAR_ARMED},
{0x04962f82, n_TASK_CHAR_SLIDE_TO_COORD},
{0x049d23f9, n_nothing},
{0x04c65beb, n_nothing},
{0x04c85e23, n_nothing},
{0x04cf0105, n_SET_CHAR_VISIBLE},
{0x04d72200, n_DO_SCREEN_FADE_IN},
{0x04f567fb, n_ADD_BLIP_FOR_PICKUP},
{0x051a131d, n_GET_ID_OF_THIS_THREAD},
{0x052a30f7, n_IS_THREAD_ACTIVE},
{0x05745aca, n_TASK_CLEAR_LOOK_AT},
{0x057a3ac7, n_GET_CHAR_HEADING},
{0x0580462a, n_SET_BLIP_AS_FRIENDLY},
{0x05966824, n_nothing},
{0x059901b9, n_nothing},
{0x05ad758a, n_IS_CHAR_FACING_CHAR},
{0x05c87c26, n_DETACH_OBJECT},
{0x05cc3da1, n_nothing},
{0x05d800a4, n_nothing},
{0x060669fe, n_nothing},
{0x061d4b5f, n_COS},
{0x062e0076, n_nothing},
{0x06441eaf, n_CHANGE_CAR_COLOUR},
{0x064621f1, n_IS_CHAR_SITTING_IDLE},
{0x067640f3, n_ABSF},
{0x06b30cbf, n_TASK_WARP_CHAR_INTO_CAR_AS_PASSENGER},
{0x06c71148, n_SET_WIDESCREEN_BORDERS},
{0x06f271b2, n_nothing},
{0x07025a4a, n_nothing},
{0x07244253, n_CLEAR_HELP},
{0x073505e0, n_SET_RANDOM_CAR_DENSITY_MULTIPLIER},
{0x07533ec9, n_GET_HUD_COLOUR},
{0x076863c9, n_nothing},
{0x077a0221, n_nothing},
{0x07bc4223, n_nothing},
{0x07e21c28, n_TASK_GUARD_ASSIGNED_DEFENSIVE_AREA},
{0x07e7104e, n_MARK_MISSION_TRAINS_AS_NO_LONGER_NEEDED},
{0x07ed1dbf, n_nothing},
{0x07ee2a45, n_nothing},
{0x08022967, n_TASK_SHOOT_AT_CHAR},
{0x080b4f21, n_COMPARE_STRING},
{0x080f3b37, n_IS_PED_DOING_DRIVEBY},
{0x081d549c, n_SET_OBJECT_ROTATION},
{0x08274ba4, n_IS_PLAYER_PLAYING},
{0x089e42c1, n_ATTACH_OBJECT_TO_OBJECT},
{0x08a015cf, n_nothing},
{0x08a308f8, n_nothing},
{0x08a453c9, n_SET_CHAR_MAX_HEALTH},
{0x08d25912, n_FIND_TIME_POSITION_IN_RECORDING},
{0x08d85cbb, n_CLEAR_THIS_PRINT},
{0x09766174, n_nothing},
{0x09c95a65, n_GET_CAR_ROLL},
{0x09db00b9, n_nothing},
{0x09dd61e1, n_GET_HEADING_FROM_VECTOR_2D},
{0x09e405db, n_nothing},
{0x0a2c70af, n_TASK_ENTER_CAR_AS_PASSENGER},
{0x0a3d60ce, n_GET_CHAR_MODEL},
{0x0a432423, n_nothing},
{0x0a462b7a, n_TASK_TURN_CHAR_TO_FACE_CHAR},
{0x0a491cff, n_PRINT},
{0x0a74017b, n_nothing},
{0x0a7e36e5, n_GET_RANDOM_CAR_IN_SPHERE_NO_SAVE},
{0x0a940e03, n_IS_SCREEN_FADING_OUT},
{0x0a9d695e, n_nothing},
{0x0a9f7ba1, n_GET_HOURS_OF_DAY},
{0x0aa202b0, n_TASK_AIM_GUN_AT_COORD},
{0x0aa73a12, n_SET_CAR_DENSITY_MULTIPLIER},
{0x0ab9317b, n_CLEAR_CHAR_LAST_DAMAGE_ENTITY},
{0x0ac92d36, n_LOCATE_CHAR_IN_CAR_3D},
{0x0b774604, n_MARK_CHAR_AS_NO_LONGER_NEEDED},
{0x0b823c8d, n_SET_CAR_COLOUR_COMBINATION},
{0x0bad1a62, n_TASK_USE_MOBILE_PHONE_TIMED},
{0x0bed1dde, n_ADD_LINE_TO_MOBILE_PHONE_CALL},
{0x0c1c7919, n_CLEAR_PED_NON_CREATION_AREA},
{0x0c2747b9, n_CLEAR_AREA_OF_CHARS},
{0x0c2a7847, n_nothing},
{0x0c7b14d9, n_nothing},
{0x0ca614e6, n_IS_CHAR_STOPPED},
{0x0caa42d0, n_nothing},
{0x0d192f80, n_SKIP_TO_END_AND_STOP_PLAYBACK_RECORDED_CAR},
{0x0d8407e9, n_nothing},
{0x0dbd5654, n_nothing},
{0x0ddd70ae, n_CREATE_MISSION_TRAIN},
{0x0de30821, n_GET_CURRENT_SCRIPTED_CONVERSATION_LINE},
{0x0e2438e5, n_IS_THIS_MODEL_A_PED},
{0x0e3b49bf, n_DELETE_CHAR},
{0x0e635761, n_IS_CONTROL_PRESSED},
{0x0e717e98, n_SET_CAR_ON_GROUND_PROPERLY},
{0x0ea118d0, n_nothing},
{0x0eaa4429, n_nothing},
{0x0eaf6a68, n_SET_PLAYBACK_SPEED},
{0x0ee34390, n_HAS_CAR_BEEN_DAMAGED_BY_WEAPON},
{0x0f002557, n_DISPLAY_TEXT},
{0x0f0269b5, n_GET_IS_WIDESCREEN},
{0x0f0d2025, n_STREAM_CUTSCENE},
{0x0f13355a, n_nothing},
{0x0f227d5a, n_TASK_HELI_MISSION},
{0x0f4b0239, n_GET_CLOSEST_CHAR},
{0x0f4c513e, n_nothing},
{0x0f634f9d, n_nothing},
{0x0fb44f54, n_IS_CHAR_ON_ANY_BIKE},
{0x0fc40275, n_IS_CHAR_IN_ANY_HELI},
{0x0fda7965, n_FIX_CAR_TYRE},
{0x0fea6230, n_nothing},
{0x0ff342b2, n_IS_CAR_IN_WATER},
{0x103f14e4, n_GET_CHAR_MELEE_ACTION_FLAG0},
{0x10776aae, n_nothing},
{0x10974b70, n_nothing},
{0x10a86cf4, n_IS_CHAR_ON_FOOT},
{0x10c75bda, n_SCRIPT_ASSERT},
{0x10cb1413, n_TASK_GO_TO_COORD_WHILE_SHOOTING},
{0x10f64fbf, n_nothing},
{0x1106579b, n_nothing},
{0x110957ef, n_SET_ALL_RANDOM_PEDS_FLEE},
{0x1114089d, n_TASK_LEAVE_ANY_CAR},
{0x112e7fb1, n_GET_CAR_SPEED_VECTOR},
{0x11612815, n_TASK_CAR_TEMP_ACTION},
{0x118a67c9, n_nothing},
{0x119a668d, n_HAS_CAR_BEEN_DAMAGED_BY_CAR},
{0x11b76edf, n_SLIDE_OBJECT},
{0x11f759de, n_HAS_CHAR_GOT_WEAPON},
{0x12067e8d, n_GET_PLAYERS_LAST_CAR_NO_SAVE},
{0x120d3155, n_nothing},
{0x126f1175, n_SET_ROMANS_MOOD},
{0x127669d3, n_TASK_COMBAT_HATED_TARGETS_AROUND_CHAR},
{0x12850007, n_nothing},
{0x1293731d, n_DELETE_CHECKPOINT},
{0x129a1569, n_IS_CAR_SIREN_ON},
{0x12a619e9, n_nothing},
{0x12a86e89, n_nothing},
{0x12c42f66, n_nothing},
{0x12d64378, n_SET_CAR_COORDINATES_NO_OFFSET},
{0x12d71b44, n_IS_SCRIPTED_SPEECH_PLAYING},
{0x12ed0bc9, n_nothing},
{0x12f20552, n_nothing},
{0x137c35ba, n_SET_CAR_PROOFS},
{0x13e4042d, n_SWITCH_PED_TO_RAGDOLL_WITH_FALL},
{0x14166075, n_nothing},
{0x142e7c40, n_GET_TIME_TIL_NEXT_STATION},
{0x142f31ef, n_TASK_SEEK_COVER_TO_COORDS},
{0x14334eee, n_DESTROY_CAM},
{0x143358d3, n_TASK_SEEK_COVER_TO_COVER_POINT},
{0x14a67125, n_OPEN_SEQUENCE_TASK},
{0x14dd5f87, n_SET_BITS_IN_RANGE},
{0x15101503, n_nothing},
{0x15285933, n_CHECK_STUCK_TIMER},
{0x152f6314, n_SET_CAM_POS},
{0x154e450e, n_SET_CHAR_SUFFERS_CRITICAL_HITS},
{0x15585a65, n_nothing},
{0x156d5236, n_HAS_CHAR_SPOTTED_CHAR_IN_FRONT},
{0x15f033a6, n_nothing},
{0x16184716, n_TURN_CAR_TO_FACE_COORD},
{0x163a1d77, n_nothing},
{0x168b1717, n_GENERATE_RANDOM_INT_IN_RANGE},
{0x16dd2d00, n_GET_CAR_SPEED},
{0x172376fe, n_WARP_CHAR_INTO_CAR_AS_PASSENGER},
{0x176f4d4c, n_nothing},
{0x17920fa7, n_DISPLAY_RADAR},
{0x17bc4531, n_LOCATE_CHAR_IN_CAR_CHAR_2D},
{0x17bc668d, n_IS_VEH_DRIVEABLE},
{0x17c37e6d, n_IS_SPECIFIC_CAM_INTERPOLATING},
{0x17e2319c, n_nothing},
{0x1817000b, n_nothing},
{0x1866612d, n_nothing},
{0x186d42a4, n_nothing},
{0x1880639c, n_TASK_SMART_FLEE_CHAR},
{0x189a2bb1, n_IS_CAR_ON_FIRE},
{0x18bd071b, n_BREAK_CAR_DOOR},
{0x18d5264d, n_nothing},
{0x18ea4926, n_LOCATE_CHAR_ANY_MEANS_CHAR_2D},
{0x18f01e80, n_WAS_CUTSCENE_SKIPPED},
{0x191b7021, n_GET_MODEL_DIMENSIONS},
{0x194f76d4, n_CONTROL_CAR_DOOR},
{0x1958471a, n_SET_CHAR_ACCURACY},
{0x19591255, n_TASK_GO_STRAIGHT_TO_COORD},
{0x195c13bc, n_GET_RANDOM_CAR_MODEL_IN_MEMORY},
{0x19976813, n_nothing},
{0x19a64c5d, n_ADD_BLIP_FOR_CHAR},
{0x19c967b5, n_SET_TEXT_COLOUR},
{0x19d006eb, n_nothing},
{0x19d16ace, n_IS_ANY_CHAR_SHOOTING_IN_AREA},
{0x19d302ae, n_nothing},
{0x1a02748f, n_nothing},
{0x1a0f56c5, n_SWITCH_PED_TO_RAGDOLL},
{0x1a1a6d83, n_GET_CHAR_DRAWABLE_VARIATION},
{0x1a212500, n_IS_CAR_UPRIGHT},
{0x1a2d7640, n_nothing},
{0x1a455e51, n_LOCATE_CHAR_ANY_MEANS_CAR_2D},
{0x1a6203ea, n_SET_PLAYER_CONTROL},
{0x1a920c02, n_CREATE_RANDOM_FEMALE_CHAR},
{0x1aaf54be, n_nothing},
{0x1ada0c3a, n_ADD_AMMO_TO_CHAR},
{0x1add68e8, n_HAS_CHAR_SPOTTED_CHAR},
{0x1ae118f4, n_IS_CAM_INTERPOLATING},
{0x1ae44443, n_GET_SAFE_PICKUP_COORDS},
{0x1b067237, n_GET_CAR_CHAR_IS_USING},
{0x1b086d33, n_nothing},
{0x1b305900, n_GET_CURRENT_BASIC_COP_MODEL},
{0x1b31390e, n_TASK_FOLLOW_NAV_MESH_TO_COORD},
{0x1b637a1c, n_nothing},
{0x1b64665b, n_nothing},
{0x1bc772ac, n_SET_GAME_CAM_PITCH},
{0x1bda0da5, n_IS_CAR_PASSENGER_SEAT_FREE},
{0x1bf67441, n_TASK_FOLLOW_NAV_MESH_TO_COORD_NO_STOP},
{0x1c132038, n_nothing},
{0x1c144e4e, n_nothing},
{0x1c35407f, n_SET_CHAR_AS_ENEMY},
{0x1c430f41, n_TASK_FOLLOW_POINT_ROUTE},
{0x1c5b7c51, n_nothing},
{0x1c623537, n_ADD_ARMOUR_TO_CHAR},
{0x1c887939, n_SET_CAM_POINT_OFFSET},
{0x1c9a376d, n_TASK_LEAVE_CAR_DONT_CLOSE_DOOR},
{0x1cb2670d, n_nothing},
{0x1d0b131a, n_IS_VEH_WINDOW_INTACT},
{0x1d334237, n_nothing},
{0x1d3f681d, n_HAVE_ANIMS_LOADED},
{0x1d6d767e, n_GET_CURRENT_TAXI_CAR_MODEL},
{0x1d8800e3, n_CHANGE_BLIP_COLOUR},
{0x1d8c324a, n_CLEAR_PRINTS},
{0x1d9853ea, n_nothing},
{0x1dbd7385, n_IS_CHAR_SITTING_IN_ANY_CAR},
{0x1dd624a0, n_HAS_CHAR_BEEN_DAMAGED_BY_CHAR},
{0x1dda54ef, n_LOCATE_CHAR_IN_CAR_2D},
{0x1df623f9, n_IS_CAR_TYRE_BURST},
{0x1e203014, n_STORE_SCORE},
{0x1e352cef, n_OPEN_CAR_DOOR},
{0x1e5c50b5, n_nothing},
{0x1e87298a, n_nothing},
{0x1e9635a9, n_TASK_CAR_DRIVE_WANDER},
{0x1ead1d7d, n_nothing},
{0x1ec10ce1, n_SIN},
{0x1ef36397, n_nothing},
{0x1f157fd3, n_TASK_COMBAT},
{0x1f40505c, n_SECUROM_SPOT_CHECK2},
{0x1f6b3ff0, n_GET_NTH_CLOSEST_CAR_NODE_WITH_HEADING},
{0x1f736f00, n_CREATE_PICKUP_WITH_AMMO},
{0x1f881a88, n_DOES_OBJECT_OF_TYPE_EXIST_AT_COORDS},
{0x1fbd3aca, n_GET_SEQUENCE_PROGRESS},
{0x1fdd4860, n_TASK_PUT_CHAR_DIRECTLY_INTO_COVER},
{0x20266a86, n_FREEZE_CHAR_POSITION},
{0x202f384e, n_nothing},
{0x20421014, n_nothing},
{0x204a6aa4, n_SET_TEXT_CENTRE},
{0x205622ac, n_CLEAR_WANTED_LEVEL},
{0x206420a6, n_GET_FRAME_TIME},
{0x208c03c9, n_nothing},
{0x20a53b7f, n_GET_CURRENT_POLICE_CAR_MODEL},
{0x20bc708e, n_nothing},
{0x20c76fd1, n_MARK_CAR_AS_NO_LONGER_NEEDED},
{0x20e74a9c, n_nothing},
{0x210a33b2, n_SET_CAR_AS_MISSION_CAR},
{0x210a4f1d, n_nothing},
{0x2119007f, n_REMOVE_PICKUP},
{0x211d390a, n_nothing},
{0x212b4014, n_UNPOINT_CAM},
{0x213308db, n_nothing},
{0x214c5455, n_FORCE_CHAR_TO_DROP_WEAPON},
{0x21b8337f, n_nothing},
{0x21c44026, n_nothing},
{0x21cc647f, n_STORE_CAR_CHAR_IS_IN_NO_SAVE},
{0x2209116c, n_nothing},
{0x22457083, n_GET_DRIVER_OF_CAR},
{0x226a7227, n_nothing},
{0x22811897, n_IS_PED_HOLDING_AN_OBJECT},
{0x228f1801, n_nothing},
{0x22aa010c, n_nothing},
{0x22dd329e, n_nothing},
{0x22e91f1f, n_SET_SEQUENCE_TO_REPEAT},
{0x23b00129, n_IS_STREAMING_ADDITIONAL_TEXT},
{0x23c15141, n_IS_CHAR_IN_AIR},
{0x23e140a9, n_GET_AMMO_IN_CHAR_WEAPON},
{0x23f772e7, n_GET_DISTANCE_BETWEEN_COORDS_3D},
{0x24367e48, n_CLEAR_AREA_OF_CARS},
{0x245f424f, n_SET_CHAR_ANIM_CURRENT_TIME},
{0x24a40229, n_SET_OBJECT_COLLISION},
{0x24c45d0d, n_DROP_OBJECT},
{0x24d467cc, n_SET_TIME_SCALE},
{0x24de2039, n_SET_CAN_BURST_CAR_TYRES},
{0x255059bb, n_SKIP_TIME_IN_PLAYBACK_RECORDED_CAR},
{0x25714be4, n_nothing},
{0x25750e4f, n_nothing},
{0x259e305f, n_TO_FLOAT},
{0x25b87bca, n_nothing},
{0x25bb7d67, n_FIRE_PED_WEAPON},
{0x261f18a3, n_TASK_START_SCENARIO_IN_PLACE},
{0x264009d3, n_nothing},
{0x264c5448, n_TASK_SIT_DOWN},
{0x266716ac, n_WAIT},
{0x2667609a, n_nothing},
{0x266d0801, n_GET_KEY_FOR_CHAR_IN_ROOM},
{0x26a1722c, n_nothing},
{0x26bc1939, n_IS_GARAGE_CLOSED},
{0x26e27605, n_TASK_LOOK_AT_COORD},
{0x2702274d, n_CREATE_CHAR_INSIDE_CAR},
{0x270c7ab3, n_SET_TRAIN_IS_STOPPED_AT_STATION},
{0x272d15fd, n_nothing},
{0x27636b69, n_nothing},
{0x27722942, n_CLEAR_AREA},
{0x27c740d0, n_TASK_LOOK_AT_OBJECT},
{0x27f87222, n_GET_CLOSEST_CAR_NODE},
{0x2880077c, n_nothing},
{0x28897ebd, n_LOAD_ADDITIONAL_TEXT},
{0x288e50a3, n_START_SCRIPT_CONVERSATION},
{0x289d3888, n_IS_CAR_IN_AREA_3D},
{0x28a73bca, n_IS_CHAR_IN_TAXI},
{0x28ee78d8, n_TASK_PLAY_ANIM},
{0x29103e08, n_TASK_COWER},
{0x29216610, n_GET_INTERIOR_AT_COORDS},
{0x29305d67, n_nothing},
{0x295c4c52, n_FREEZE_CAR_POSITION},
{0x29827605, n_nothing},
{0x29ae70a8, n_nothing},
{0x29d46ff4, n_IS_PLAYER_READY_FOR_CUTSCENE},
{0x29d91f3d, n_nothing},
{0x2a171915, n_HAS_SCRIPT_LOADED},
{0x2a221e97, n_LOCATE_CAR_3D},
{0x2a2959da, n_TASK_GO_TO_COORD_WHILE_AIMING},
{0x2a3f654a, n_SET_MISSION_TRAIN_COORDINATES},
{0x2a491a70, n_PAUSE_SCRIPTED_CONVERSATION},
{0x2a5262c0, n_nothing},
{0x2a58578b, n_SET_CHAR_INVINCIBLE},
{0x2a611607, n_DOES_TEXT_LABEL_EXIST},
{0x2a7413eb, n_SET_CHAR_COLLISION},
{0x2a7475d8, n_GET_DEAD_CHAR_PICKUP_COORDS},
{0x2aab340a, n_IS_CAR_DEAD},
{0x2ae87b02, n_nothing},
{0x2ae979dc, n_nothing},
{0x2b0a05e0, n_GET_ENGINE_HEALTH},
{0x2b416a06, n_nothing},
{0x2b5c06e6, n_GET_CHAR_COORDINATES},
{0x2b670cd0, n_PLAYER_HAS_GREYED_OUT_STARS},
{0x2b7c5cfb, n_HIDE_CHAR_WEAPON_FOR_SCRIPTED_CUTSCENE},
{0x2b856faa, n_nothing},
{0x2b8a0c6b, n_nothing},
{0x2bb9620f, n_GET_WATER_HEIGHT},
{0x2bc44d7d, n_nothing},
{0x2bcd1eca, n_TERMINATE_THIS_SCRIPT},
{0x2bdf7b7e, n_TASK_SEEK_COVER_FROM_POS},
{0x2c18736e, n_TASK_DRIVE_POINT_ROUTE},
{0x2c297c5d, n_SQRT},
{0x2c591ccd, n_nothing},
{0x2c835642, n_GET_PETROL_TANK_HEALTH},
{0x2c8a5404, n_PRINT_BIG},
{0x2c9e0483, n_nothing},
{0x2cbe4daf, n_TASK_SIT_DOWN_ON_SEAT},
{0x2cd52c5c, n_DETACH_PED},
{0x2d432eab, n_GET_CAR_COORDINATES},
{0x2d5611d4, n_CAM_IS_SPHERE_VISIBLE},
{0x2d7a725d, n_nothing},
{0x2d9c3d5e, n_TASK_SEEK_COVER_FROM_PED},
{0x2dd35b3f, n_TASK_LOOK_AT_CHAR},
{0x2dde3785, n_nothing},
{0x2e291239, n_IS_CAR_UPSIDEDOWN},
{0x2e5b068f, n_GET_CURRENT_DATE},
{0x2e5c36c0, n_SET_CHAR_CANT_BE_DRAGGED_OUT},
{0x2e9b1f77, n_nothing},
{0x2e9e149d, n_nothing},
{0x2ed90276, n_nothing},
{0x2ef60aa6, n_nothing},
{0x2f0718ca, n_nothing},
{0x2f1d6843, n_CREATE_CAR},
{0x2f206763, n_nothing},
{0x2f2226e5, n_HAS_PICKUP_BEEN_COLLECTED},
{0x2f2f51e9, n_nothing},
{0x2f877e8a, n_SMASH_GLASS_ON_OBJECT},
{0x2f9751e2, n_nothing},
{0x2fa55669, n_SAY_AMBIENT_SPEECH_WITH_VOICE},
{0x2fc728bb, n_CREATE_RANDOM_MALE_CHAR},
{0x2fd83fb5, n_nothing},
{0x301545fd, n_GET_NTH_INTEGER_IN_STRING},
{0x302e113d, n_nothing},
{0x307a4b8e, n_IS_CHAR_TOUCHING_VEHICLE},
{0x30975326, n_FIRE_SINGLE_BULLET},
{0x309c265b, n_IS_CHAR_SITTING_IN_CAR},
{0x30a65021, n_HAS_CHAR_BEEN_DAMAGED_BY_CAR},
{0x30ba2716, n_TASK_PLAY_ANIM_WITH_ADVANCED_FLAGS},
{0x30c54cd2, n_nothing},
{0x30cd2f1f, n_IS_PLAYER_CONTROL_ON},
{0x30d27eb1, n_nothing},
{0x30d427b4, n_IS_PLAYER_FREE_AIMING_AT_CHAR},
{0x319e3a87, n_TASK_TOGGLE_DUCK},
{0x31cd5f18, n_CREATE_RANDOM_CHAR_AS_DRIVER},
{0x31e25160, n_SET_PLAYER_CONTROL_ADVANCED},
{0x31fc3392, n_nothing},
{0x323806b1, n_nothing},
{0x324d1594, n_IS_CHAR_SHOOTING},
{0x32501b1e, n_SETTIMERA},
{0x32517ae2, n_TASK_FLEE_CHAR_ANY_MEANS},
{0x32593711, n_nothing},
{0x32653482, n_IS_CHAR_RESPONDING_TO_EVENT},
{0x326e2886, n_GET_CAR_UPRIGHT_VALUE},
{0x32d3165d, n_nothing},
{0x332f0e9a, n_GET_STRING_FROM_TEXT_FILE},
{0x33565078, n_nothing},
{0x335e603b, n_REQUEST_MISSION_AUDIO_BANK},
{0x337957af, n_DISPLAY_TEXT_WITH_2_NUMBERS},
{0x33d756a0, n_TASK_CHAR_SLIDE_TO_COORD_HDG_RATE},
{0x33e0601d, n_GET_STRING_WIDTH_WITH_NUMBER},
{0x33f8250b, n_nothing},
{0x34574b2a, n_TASK_PLAY_ANIM_SECONDARY_UPPER_BODY},
{0x348d7af5, n_IS_CAM_ACTIVE},
{0x34cb6291, n_nothing},
{0x3514533b, n_nothing},
{0x351f4c86, n_nothing},
{0x352865d2, n_nothing},
{0x35694ddc, n_TIMESTEP},
{0x356c2ddb, n_LOAD_ALL_PATH_NODES},
{0x358e21c5, n_IS_CHAR_ON_FIRE},
{0x35a97b73, n_EXTINGUISH_FIRE_AT_POINT},
{0x360e2977, n_nothing},
{0x36273536, n_TASK_CAR_MISSION},
{0x362b7d1b, n_ENABLE_SCENE_STREAMING},
{0x36537ce1, n_TASK_FOLLOW_NAV_MESH_AND_SLIDE_TO_COORD},
{0x366b0444, n_IS_AUTO_AIMING_ON},
{0x36a33c21, n_TASK_PERFORM_SEQUENCE},
{0x36f70af6, n_LOCATE_CAR_2D},
{0x36fc5cfb, n_nothing},
{0x371467e0, n_GET_CLOSEST_CAR_NODE_WITH_HEADING},
{0x372c7b2a, n_SET_OBJECT_VISIBLE},
{0x375d6223, n_CREATE_RANDOM_CHAR},
{0x375f145d, n_IS_PLAYBACK_GOING_ON_FOR_CAR},
{0x37890b14, n_TRAIN_LEAVE_STATION},
{0x37ac2a95, n_MARK_MISSION_TRAIN_AS_NO_LONGER_NEEDED},
{0x384b3876, n_GET_TIME_OF_DAY},
{0x38861f3a, n_IS_PLAYER_SCRIPT_CONTROL_ON},
{0x38905687, n_nothing},
{0x394e733e, n_SET_CAR_CAN_BE_DAMAGED},
{0x39551b76, n_SET_BIT},
{0x399e1a43, n_SET_ALL_CAR_GENERATORS_BACK_TO_ACTIVE},
{0x39c2663e, n_TASK_CAR_MISSION_PED_TARGET},
{0x39f62bfb, n_nothing},
{0x3a115d9d, n_nothing},
{0x3a244927, n_nothing},
{0x3a774777, n_nothing},
{0x3a7b78c5, n_GET_CHAR_TEXTURE_VARIATION},
{0x3ab06137, n_IS_CHAR_TOUCHING_OBJECT},
{0x3ac85db1, n_GET_CHAR_PROP_INDEX},
{0x3acc1794, n_CHANGE_BLIP_DISPLAY},
{0x3ae77439, n_WARP_CHAR_FROM_CAR_TO_CAR},
{0x3b0c6738, n_HAS_DEATHARREST_EXECUTED},
{0x3b2e3198, n_nothing},
{0x3b4c2e2e, n_SETTIMERB},
{0x3b4f1eba, n_ADD_CAM_SPLINE_NODE},
{0x3b977fd4, n_GET_CHAR_VELOCITY},
{0x3bca4aca, n_nothing},
{0x3bda562e, n_PRINT_WITH_NUMBER_NOW},
{0x3bdb4496, n_GET_CAR_FORWARD_Y},
{0x3bf93ed7, n_SET_PED_DIES_WHEN_INJURED},
{0x3c116620, n_CLEAR_CHAR_TASKS_IMMEDIATELY},
{0x3c2a3334, n_nothing},
{0x3c3e5fa0, n_LOCATE_CHAR_ON_FOOT_CAR_3D},
{0x3c756e54, n_GET_CHAR_ARMOUR},
{0x3c78449f, n_POP_CAR_BOOT},
{0x3c7c3e89, n_nothing},
{0x3c997e4c, n_nothing},
{0x3ca23254, n_IS_SCRIPTED_CONVERSATION_ONGOING},
{0x3ce05e7c, n_nothing},
{0x3d003090, n_LOCATE_CHAR_ON_FOOT_3D},
{0x3d385f6d, n_DOES_GROUP_EXIST},
{0x3d562f78, n_FIX_CAR},
{0x3dab7d72, n_SET_PED_NON_CREATION_AREA},
{0x3daf3f94, n_nothing},
{0x3dbf53e0, n_nothing},
{0x3e156afc, n_GET_CHAR_SPEED},
{0x3e251ade, n_IS_PED_RAGDOLL},
{0x3e441a58, n_LOCATE_CHAR_ANY_MEANS_CHAR_3D},
{0x3e5b7e59, n_nothing},
{0x3e6137cb, n_TASK_GUARD_CURRENT_POSITION},
{0x3e7d3074, n_ADD_BLIP_FOR_COORD},
{0x3ea5269d, n_nothing},
{0x3ebe11b9, n_ACTIVATE_SCRIPTED_CAMS},
{0x3efa66e8, n_nothing},
{0x3efc1a7d, n_ATTACH_PED_TO_CAR},
{0x3f1f51e0, n_nothing},
{0x3f413561, n_SET_ENGINE_HEALTH},
{0x3f4950ac, n_SET_TRAIN_SPEED},
{0x3fa651a7, n_nothing},
{0x3fb22ee2, n_TASK_DRIVE_BY},
{0x3fb72d27, n_GET_TRAIN_CABOOSE},
{0x3fb83379, n_nothing},
{0x3ff16cbc, n_CLEAR_RELATIONSHIP},
{0x3fff4de9, n_GET_CHAR_READY_TO_BE_EXECUTED},
{0x4013147b, n_nothing},
{0x405b02b7, n_VMAG},
{0x405b16cf, n_nothing},
{0x406a035e, n_GET_CLOSEST_MAJOR_CAR_NODE},
{0x40a708a6, n_nothing},
{0x417f6ebd, n_TASK_USE_MOBILE_PHONE},
{0x418d0889, n_nothing},
{0x41ab3c30, n_GET_PLAYER_GROUP},
{0x41e45be5, n_TASK_EVERYONE_LEAVE_CAR},
{0x41f27499, n_CREATE_CHECKPOINT},
{0x41fa2d0c, n_nothing},
{0x42690f6b, n_nothing},
{0x426a4ed8, n_nothing},
{0x42941472, n_IS_CHAR_SHOOTING_IN_AREA},
{0x42d250a7, n_DO_SCREEN_FADE_OUT_UNHACKED},
{0x4342350c, n_nothing},
{0x434611a3, n_APPLY_FORCE_TO_CAR},
{0x43475bb3, n_GET_PED_BONE_POSITION},
{0x43573596, n_SET_VEHICLE_QUATERNION},
{0x4371502a, n_nothing},
{0x437d247e, n_SET_CHAR_AMMO},
{0x437d3e19, n_PLAYSTATS_MISSION_PASSED},
{0x438f6ecb, n_APPLY_FORCE_TO_OBJECT},
{0x43a13718, n_nothing},
{0x43a67f1b, n_RESTART_SCRIPTED_CONVERSATION},
{0x43cc0913, n_nothing},
{0x43e42686, n_SET_CAM_ACTIVE},
{0x43f5151f, n_TASK_WANDER_STANDARD},
{0x43f7517d, n_PRINT_HELP_FOREVER},
{0x440d0a91, n_SET_CHAR_ONLY_DAMAGED_BY_PLAYER},
{0x4414660b, n_IS_CHAR_IN_ANY_POLICE_VEHICLE},
{0x442b1c1d, n_CREATE_CHAR_AS_PASSENGER},
{0x4437501b, n_TASK_AIM_GUN_AT_CHAR},
{0x44414e60, n_SET_CAM_PROPAGATE},
{0x4458184a, n_nothing},
{0x447b154b, n_nothing},
{0x4496175c, n_POINT_CAM_AT_COORD},
{0x44984033, n_nothing},
{0x449f4165, n_GET_OFFSET_FROM_OBJECT_IN_WORLD_COORDS},
{0x44a30283, n_IS_CHAR_IN_AREA_3D},
{0x44d349d9, n_nothing},
{0x44d56f66, n_nothing},
{0x44ea2669, n_GET_DOOR_ANGLE_RATIO},
{0x45345838, n_GET_OBJECT_PED_IS_HOLDING},
{0x453f587d, n_HAS_CAR_RECORDING_BEEN_LOADED},
{0x459a7f23, n_IS_THIS_PRINT_BEING_DISPLAYED},
{0x45ce21ca, n_nothing},
{0x45d23711, n_nothing},
{0x45db5fe9, n_IS_CHAR_IN_MODEL},
{0x45e80bf7, n_nothing},
{0x45f32596, n_nothing},
{0x45fb5ce1, n_SET_GAME_CAM_HEADING},
{0x460837f9, n_nothing},
{0x460d2ebb, n_nothing},
{0x46531797, n_DOES_CHAR_EXIST},
{0x4674049b, n_VDIST},
{0x4678769c, n_TASK_CLIMB},
{0x46803cfa, n_GET_CAR_HEADING},
{0x46953225, n_DOES_CAM_EXIST},
{0x46b5523b, n_SET_CHAR_HEADING},
{0x46c41ea8, n_SET_OBJECT_HEALTH},
{0x47147ec5, n_nothing},
{0x4727446b, n_nothing},
{0x472e65d6, n_nothing},
{0x47381e59, n_DESTROY_THREAD},
{0x475267b0, n_SET_TRAIN_FORCED_TO_SLOW_DOWN},
{0x47787a40, n_TASK_USE_NEAREST_SCENARIO_TO_POS_WARP},
{0x47a21100, n_GET_CAR_FORWARD_X},
{0x47d9437c, n_nothing},
{0x47e50bd3, n_INIT_CUTSCENE},
{0x48252e33, n_DOES_SCENARIO_EXIST_IN_AREA},
{0x482b2b74, n_TASK_PLAY_ANIM_SECONDARY_IN_CAR},
{0x4832644e, n_HAS_ADDITIONAL_TEXT_LOADED},
{0x484964fe, n_REMOVE_CAR_RECORDING},
{0x48573cf7, n_nothing},
{0x486f3d93, n_PLAY_AUDIO_EVENT},
{0x48726b45, n_nothing},
{0x48740598, n_SET_CAM_BEHIND_PED},
{0x48850e66, n_GET_STRING_WIDTH_WITH_STRING},
{0x49261ba6, n_FLOOR},
{0x493b655b, n_MARK_OBJECT_AS_NO_LONGER_NEEDED},
{0x495b0b6f, n_POINT_CAM_AT_PED},
{0x495d445f, n_nothing},
{0x495d6021, n_IS_CHAR_DUCKING},
{0x498b3be4, n_TASK_GO_STRAIGHT_TO_COORD_RELATIVE_TO_CAR},
{0x499700ef, n_SET_DRIVE_TASK_CRUISE_SPEED},
{0x499c0c01, n_nothing},
{0x49a75618, n_IS_STRING_NULL},
{0x49b6525c, n_SET_CAR_HEALTH},
{0x49da4f9e, n_GET_OBJECT_COORDINATES},
{0x49ea22c8, n_nothing},
{0x4a000f52, n_IS_CAR_STOPPED},
{0x4a1d15d5, n_nothing},
{0x4a2c5544, n_TASK_LOOK_AT_VEHICLE},
{0x4a3d6d97, n_CREATE_EMERGENCY_SERVICES_CAR_THEN_WALK},
{0x4a673763, n_CREATE_CHAR},
{0x4a7802cb, n_IS_CHAR_FATALLY_INJURED},
{0x4a802e89, n_EXPLODE_CHAR_HEAD},
{0x4a904476, n_nothing},
{0x4aa762a4, n_nothing},
{0x4ab470f3, n_CLEAR_CHAR_TASKS},
{0x4ac023c4, n_nothing},
{0x4acb039b, n_GET_OBJECT_HEALTH},
{0x4adb6f79, n_SET_CAM_SPLINE_DURATION},
{0x4af73456, n_nothing},
{0x4b6c2256, n_GET_CHAR_HEALTH},
{0x4b920e81, n_nothing},
{0x4baf0213, n_TRIGGER_MISSION_COMPLETE_AUDIO},
{0x4bb9178a, n_nothing},
{0x4bf36a32, n_nothing},
{0x4c1e3a64, n_nothing},
{0x4c3c1f3c, n_SWITCH_ROADS_OFF},
{0x4c5475e3, n_nothing},
{0x4c7b7a29, n_nothing},
{0x4cb729f1, n_IS_CONTROL_JUST_PRESSED},
{0x4cc81fcb, n_nothing},
{0x4cd43e46, n_nothing},
{0x4d3547d1, n_LOCATE_CHAR_IN_CAR_CAR_3D},
{0x4d417cd3, n_GET_CAR_HEALTH},
{0x4d6665f7, n_nothing},
{0x4da362b0, n_LOCATE_CHAR_ON_FOOT_CHAR_3D},
{0x4daf2c87, n_PLAY_SOUND_FRONTEND},
{0x4ddb5d59, n_nothing},
{0x4de152a0, n_CREATE_OBJECT},
{0x4dfe09d6, n_FLASH_BLIP},
{0x4e2260b9, n_START_NEW_SCRIPT},
{0x4e61480a, n_HAS_MODEL_LOADED},
{0x4ead730e, n_CAR_STILL_ON_RECORDED_PATH},
{0x4ecb2267, n_IS_CHAR_INJURED},
{0x4ece1ad2, n_HAS_CUTSCENE_FINISHED},
{0x4f37648c, n_nothing},
{0x4f5d027c, n_SET_OBJECT_HEADING},
{0x4f705478, n_nothing},
{0x4fb30db6, n_nothing},
{0x4fe23f25, n_GET_WEAPONTYPE_MODEL},
{0x4fe923dc, n_SET_MISSION_FLAG},
{0x4ff71989, n_nothing},
{0x502b5185, n_REQUEST_MODEL},
{0x505518a2, n_EXPLODE_CAR},
{0x505d37d8, n_IS_THIS_HELP_MESSAGE_BEING_DISPLAYED},
{0x506c2898, n_nothing},
{0x5086785f, n_OPEN_GARAGE},
{0x50bb02f7, n_PLAYSTATS_MISSION_FAILED},
{0x50dc54b3, n_nothing},
{0x50ee161f, n_LOCATE_CHAR_ON_FOOT_2D},
{0x511454a9, n_GET_PLAYER_CHAR},
{0x51517b11, n_TASK_TURN_CHAR_TO_FACE_COORD},
{0x51546112, n_nothing},
{0x51870c68, n_nothing},
{0x51a06698, n_GET_CAM_ROT},
{0x51ad2993, n_nothing},
{0x51e14c1b, n_SET_WANTED_MULTIPLIER},
{0x51f54148, n_nothing},
{0x52100540, n_SET_TIME_OF_DAY},
{0x5213511b, n_nothing},
{0x52202e76, n_TASK_PLAY_ANIM_NON_INTERRUPTABLE},
{0x524c4cb5, n_TASK_STAND_STILL},
{0x52632919, n_DISPLAY_HUD},
{0x526b048c, n_nothing},
{0x52c83902, n_nothing},
{0x52ce5d9f, n_nothing},
{0x52d34ed3, n_nothing},
{0x52f543a3, n_nothing},
{0x52fd30eb, n_SET_OBJECT_COORDINATES},
{0x5328068b, n_nothing},
{0x53335a45, n_START_PLAYBACK_RECORDED_CAR},
{0x53591dd7, n_START_CUTSCENE_NOW},
{0x5373544e, n_IS_BIT_SET},
{0x537379a8, n_ADD_SCORE},
{0x53f34027, n_HAS_CHAR_ANIM_FINISHED},
{0x540f2df7, n_SET_PED_DENSITY_MULTIPLIER},
{0x542d499e, n_ADD_NEW_CONVERSATION_SPEAKER},
{0x546f5326, n_nothing},
{0x552b2224, n_DELETE_ALL_TRAINS},
{0x554014f1, n_GET_MAXIMUM_NUMBER_OF_PASSENGERS},
{0x554053ed, n_nothing},
{0x55444602, n_IS_CAR_DOOR_FULLY_OPEN},
{0x555d3b8c, n_GET_CHAR_ANIM_CURRENT_TIME},
{0x557c076c, n_nothing},
{0x557c3641, n_SET_HELI_BLADES_FULL_SPEED},
{0x558c4259, n_nothing},
{0x55d470c2, n_SET_CAM_FOV},
{0x55e00e7e, n_nothing},
{0x561471fb, n_nothing},
{0x56553f38, n_SWITCH_ROADS_ON},
{0x567b6c56, n_SET_CAR_COORDINATES},
{0x56a70f57, n_nothing},
{0x56ad2409, n_nothing},
{0x56b8674f, n_CLOSE_ALL_CAR_DOORS},
{0x56f37a81, n_nothing},
{0x571152f5, n_GET_VEHICLE_DIRT_LEVEL},
{0x5731084a, n_REMOVE_CHAR_ELEGANTLY},
{0x575a3431, n_nothing},
{0x575e2880, n_SET_CHAR_HEALTH},
{0x577a699e, n_ATTACH_OBJECT_TO_PED},
{0x57c758f0, n_SET_CHAR_COORDINATES_NO_OFFSET},
{0x57db70ce, n_ABORT_SCRIPTED_CONVERSATION},
{0x57f46b33, n_IS_THIS_MODEL_A_BIKE},
{0x57f7558b, n_GET_GAME_VIEWPORT_ID},
{0x583a7a8b, n_IS_PLAYER_PRESSING_HORN},
{0x58493b8e, n_IS_BULLET_IN_AREA},
{0x58a6457c, n_IS_PLAYER_TARGETTING_CHAR},
{0x58ae7c1d, n_GET_BITS_IN_RANGE},
{0x58ba4401, n_nothing},
{0x58dd4ccc, n_LOCATE_CHAR_ANY_MEANS_CAR_3D},
{0x58f5023f, n_nothing},
{0x590a6f04, n_ASIN},
{0x590a6ff4, n_DOES_BLIP_EXIST},
{0x59471b11, n_IS_CHAR_ON_SCREEN},
{0x59523479, n_TASK_STAND_GUARD},
{0x5996315e, n_CONVERT_INT_TO_PLAYERINDEX},
{0x59b425da, n_GET_BLIP_COLOUR},
{0x59da4975, n_nothing},
{0x59e3553f, n_IS_CAR_ON_SCREEN},
{0x59ee3a11, n_IS_SCREEN_FADED_OUT},
{0x59fd4e83, n_nothing},
{0x5a196b79, n_nothing},
{0x5a1c52c7, n_GET_NUMBER_OF_INSTANCES_OF_STREAMED_SCRIPT},
{0x5a495abe, n_DISPLAY_TEXT_WITH_NUMBER},
{0x5a535133, n_nothing},
{0x5a676bcd, n_nothing},
{0x5ab8289f, n_GET_CURRENT_CHAR_WEAPON},
{0x5afe791f, n_IS_CAR_DOOR_DAMAGED},
{0x5b262142, n_nothing},
{0x5b4452f3, n_nothing},
{0x5bb767ad, n_LOCATE_CHAR_ANY_MEANS_2D},
{0x5bc10979, n_nothing},
{0x5bc4602d, n_GET_ANGLE_BETWEEN_2D_VECTORS},
{0x5be1238d, n_IS_AREA_OCCUPIED},
{0x5be30681, n_GET_NUMBER_OF_PASSENGERS},
{0x5bf03315, n_TASK_ENTER_CAR_AS_DRIVER},
{0x5c083072, n_CLOSE_GARAGE},
{0x5c422066, n_nothing},
{0x5c4b1a8a, n_nothing},
{0x5c723f31, n_IS_NON_FRAG_OBJECT_SMASHED},
{0x5c825d83, n_IS_PED_IN_COVER},
{0x5c832c1f, n_SET_CREATE_RANDOM_COPS},
{0x5c8c2e39, n_IS_CHAR_GETTING_IN_TO_A_CAR},
{0x5c8c7f9e, n_nothing},
{0x5c9807ca, n_TASK_CHAT_WITH_CHAR},
{0x5c9863f6, n_nothing},
{0x5cc55619, n_GET_OBJECT_MODEL},
{0x5cd32071, n_nothing},
{0x5cd64d63, n_CAN_CREATE_RANDOM_CHAR},
{0x5cf1303d, n_nothing},
{0x5cf149c8, n_SAY_AMBIENT_SPEECH},
{0x5d1425df, n_IS_SCREEN_FADING_IN},
{0x5d154995, n_SET_TRAIN_STOPS_FOR_STATIONS},
{0x5d1c0a6a, n_SECUROM_SPOT_CHECK3},
{0x5d622498, n_SET_MAX_WANTED_LEVEL},
{0x5d786eee, n_EXTINGUISH_CHAR_FIRE},
{0x5d877285, n_GET_SAFE_POSITION_FOR_CHAR},
{0x5d900560, n_START_PLAYBACK_RECORDED_CAR_USING_AI},
{0x5dc456de, n_SET_CHAR_MOVE_ANIM_SPEED_MULTIPLIER},
{0x5de43980, n_HAS_CUTSCENE_LOADED},
{0x5e061170, n_nothing},
{0x5e0713b2, n_IS_SCREEN_FADED_IN},
{0x5e0f611e, n_SET_GROUP_MEMBER},
{0x5e486aa1, n_IS_PED_FLEEING},
{0x5e564cff, n_ATTACH_CAM_TO_VEHICLE},
{0x5e702e2c, n_TASK_PAUSE},
{0x5e756b51, n_GET_CHAR_IN_CAR_PASSENGER_SEAT},
{0x5e7a620e, n_SHUT_CAR_DOOR},
{0x5e97106e, n_TASK_JUMP},
{0x5ea84115, n_SET_CHAR_NEVER_TARGETTED},
{0x5ed03255, n_nothing},
{0x5f182e21, n_nothing},
{0x5f2f1680, n_nothing},
{0x5f3b6079, n_ALTER_WANTED_LEVEL_NO_DROP},
{0x5f456b53, n_nothing},
{0x5f4571e5, n_USING_STANDARD_CONTROLS},
{0x5f58606a, n_SET_CHAR_READY_TO_BE_EXECUTED},
{0x5f752f19, n_START_CUTSCENE},
{0x5f8c3937, n_GET_TOTAL_DURATION_OF_CAR_RECORDING},
{0x5f9218c3, n_DO_SCREEN_FADE_IN_UNHACKED},
{0x5fbe5f52, n_REGISTER_MISSION_PASSED},
{0x5fd24fea, n_nothing},
{0x5fe95249, n_nothing},
{0x5ff84497, n_GET_CAR_MODEL},
{0x6045426e, n_DAMAGE_CHAR},
{0x60964db8, n_IS_BULLET_IN_BOX},
{0x60ad2fe0, n_nothing},
{0x60c22e93, n_GET_CAM_POS},
{0x60c80ec9, n_ALTER_WANTED_LEVEL},
{0x60d94fa7, n_PLAYSTATS_MISSION_CANCELLED},
{0x60ec0540, n_SET_CHAR_AS_MISSION_CHAR},
{0x60fb61a7, n_nothing},
{0x610157c9, n_IS_CHAR_IN_ANGLED_AREA_3D},
{0x61064783, n_nothing},
{0x61487dbf, n_HAS_CAR_BEEN_DAMAGED_BY_CHAR},
{0x614a3353, n_DESTROY_ALL_CAMS},
{0x616f492c, n_nothing},
{0x61822a3c, n_SET_CHAR_RELATIONSHIP_GROUP},
{0x61965eb3, n_nothing},
{0x619e7657, n_nothing},
{0x61d07789, n_nothing},
{0x61da102e, n_IS_INTERIOR_SCENE},
{0x61ee5c9a, n_GET_CAR_PITCH},
{0x61f40670, n_nothing},
{0x620c26d8, n_nothing},
{0x6251618f, n_SWITCH_ROADS_BACK_TO_ORIGINAL},
{0x627f3275, n_nothing},
{0x62984ab7, n_TIMERB},
{0x62bc0aee, n_IS_THIS_MODEL_A_VEHICLE},
{0x62e319c6, n_GET_PLAYER_ID},
{0x62ea75e0, n_IS_THIS_MODEL_A_HELI},
{0x62ef058e, n_nothing},
{0x62fe6290, n_DELETE_OBJECT},
{0x6342018a, n_GET_SOUND_ID},
{0x63576e53, n_SECUROM_SPOT_CHECK1},
{0x63737d31, n_FORCE_WEATHER_NOW},
{0x63a40f58, n_EXTINGUISH_CAR_FIRE},
{0x63ab65dc, n_nothing},
{0x63af5057, n_nothing},
{0x63b87ebe, n_nothing},
{0x63da2195, n_nothing},
{0x63de7a05, n_nothing},
{0x63e7509e, n_IS_PLAYER_FREE_FOR_AMBIENT_TASK},
{0x64302f16, n_SET_CHAR_DUCKING},
{0x64660709, n_GET_STRING_WIDTH},
{0x649316b7, n_REMOVE_CHAR_FROM_GROUP},
{0x64f37f05, n_nothing},
{0x65490a3d, n_nothing},
{0x65536ecf, n_nothing},
{0x65752c65, n_nothing},
{0x65a80992, n_IS_GARAGE_OPEN},
{0x65bb0060, n_SET_CAR_FORWARD_SPEED},
{0x65de621c, n_DO_SCREEN_FADE_OUT},
{0x65f874de, n_REQUEST_ANIMS},
{0x664d06ff, n_TASK_GO_TO_CHAR},
{0x669d053f, n_IS_USING_CONTROLLER},
{0x66d57cc4, n_CLEAR_BIT},
{0x66dd4f67, n_nothing},
{0x66f47727, n_nothing},
{0x6702757c, n_LOCK_CAR_DOORS},
{0x673e4cd2, n_IS_CHAR_PLAYING_ANIM},
{0x674d6f8e, n_IS_GROUP_MEMBER},
{0x675e5940, n_CREATE_PICKUP_ROTATE},
{0x676b6bca, n_IS_EXPLOSION_IN_AREA},
{0x676f0004, n_nothing},
{0x678813a4, n_GET_CURRENT_PLAYBACK_NUMBER_FOR_CAR},
{0x679934f9, n_IS_PLAYER_TARGETTING_OBJECT},
{0x67a42263, n_DOES_VEHICLE_EXIST},
{0x67c82864, n_GET_WATER_HEIGHT_NO_WAVES},
{0x67d83807, n_nothing},
{0x67d908df, n_SWITCH_PED_PATHS_ON},
{0x68232d31, n_TASK_HANDS_UP},
{0x683927f5, n_nothing},
{0x68664078, n_nothing},
{0x687107ca, n_GET_DISTANCE_BETWEEN_COORDS_2D},
{0x68855be7, n_IS_CHAR_IN_MELEE_COMBAT},
{0x689d0f5f, n_SET_CHAR_COORDINATES},
{0x68ab2dd9, n_nothing},
{0x68b829c7, n_nothing},
{0x68ea6ebe, n_IS_MESSAGE_BEING_DISPLAYED},
{0x68f06a02, n_nothing},
{0x68ff7165, n_GET_HASH_KEY},
{0x690d344f, n_BURST_CAR_TYRE},
{0x691970fd, n_nothing},
{0x693d7b21, n_nothing},
{0x694a0dc1, n_CREATE_CAM},
{0x695c429d, n_nothing},
{0x69604ae2, n_nothing},
{0x69715285, n_TASK_CAR_DRIVE_TO_COORD},
{0x698f6172, n_IS_MOBILE_PHONE_CALL_ONGOING},
{0x698f762e, n_nothing},
{0x69a72c50, n_nothing},
{0x69ae0805, n_VDIST2},
{0x69b140f6, n_nothing},
{0x69ce154f, n_SET_CAR_GENERATORS_ACTIVE_IN_AREA},
{0x69ec0e70, n_nothing},
{0x69f02ba0, n_POINT_CAM_AT_VEHICLE},
{0x6a0a724c, n_nothing},
{0x6a6b4f18, n_IS_CHAR_DEAD},
{0x6a77506a, n_WARP_CHAR_FROM_CAR_TO_COORD},
{0x6a7e47c9, n_nothing},
{0x6a90123d, n_nothing},
{0x6a9033b3, n_nothing},
{0x6a9a3b1f, n_IS_OBJECT_ON_SCREEN},
{0x6a9f01af, n_REQUEST_ADDITIONAL_TEXT},
{0x6aa20b7e, n_SWITCH_PED_ROADS_BACK_TO_ORIGINAL},
{0x6adf2929, n_nothing},
{0x6b2f3e97, n_nothing},
{0x6b85214e, n_TASK_LEAVE_CAR},
{0x6ba520f0, n_REMOVE_ALL_CHAR_WEAPONS},
{0x6bac2781, n_nothing},
{0x6c213305, n_NEW_SCRIPTED_CONVERSATION},
{0x6c3b5917, n_IS_MISSION_COMPLETE_PLAYING},
{0x6c403acc, n_IS_CHAR_MODEL},
{0x6c5871d6, n_GET_VEHICLE_QUATERNION},
{0x6c6f6052, n_nothing},
{0x6cac3d62, n_GET_CAR_COLOURS},
{0x6cb14354, n_nothing},
{0x6cc1560f, n_TASK_SIT_DOWN_INSTANTLY},
{0x6ce00370, n_nothing},
{0x6cf248fd, n_HAS_THIS_ADDITIONAL_TEXT_LOADED},
{0x6cf44dd6, n_SET_CURRENT_CHAR_WEAPON},
{0x6d0e1bce, n_LOCATE_CHAR_ANY_MEANS_OBJECT_3D},
{0x6d21564d, n_ADD_BLIP_FOR_CAR},
{0x6d6a1261, n_TASK_ACHIEVE_HEADING},
{0x6d795ec0, n_GET_LENGTH_OF_STRING_WITH_THIS_TEXT_LABEL},
{0x6d902ee3, n_GET_GROUND_Z_FOR_3D_COORD},
{0x6d9538e1, n_SET_CHAR_RELATIONSHIP},
{0x6dab78cd, n_DOES_OBJECT_EXIST},
{0x6db26e07, n_HAS_CHAR_BEEN_DAMAGED_BY_WEAPON},
{0x6db47487, n_LOCATE_OBJECT_3D},
{0x6e0026ef, n_nothing},
{0x6e0a438a, n_nothing},
{0x6e2b38f3, n_nothing},
{0x6e2e55b5, n_nothing},
{0x6e435bde, n_IS_SNIPER_BULLET_IN_AREA},
{0x6e4e1bec, n_IS_HELP_MESSAGE_BEING_DISPLAYED},
{0x6e856548, n_nothing},
{0x6e8f7fa4, n_nothing},
{0x6e904c1a, n_nothing},
{0x6ea72622, n_nothing},
{0x6ea92fd5, n_IS_THIS_MODEL_A_CAR},
{0x6ed83424, n_nothing},
{0x6f363a21, n_TASK_WARP_CHAR_INTO_CAR_AS_DRIVER},
{0x6f760759, n_nothing},
{0x6f9256df, n_nothing},
{0x6fc75abd, n_nothing},
{0x6ffe0dfd, n_REQUEST_SCRIPT},
{0x701f4004, n_IS_OBJECT_ATTACHED},
{0x705231a9, n_TASK_SHOOT_AT_COORD},
{0x705a6ed9, n_nothing},
{0x706707e6, n_START_NEW_SCRIPT_WITH_ARGS},
{0x709154fc, n_GIVE_DELAYED_WEAPON_TO_CHAR},
{0x70bb021a, n_nothing},
{0x70cc1487, n_ADD_BLIP_FOR_OBJECT},
{0x70ea2b89, n_nothing},
{0x71076bba, n_PRINT_HELP},
{0x710b2bd3, n_nothing},
{0x7110790b, n_nothing},
{0x71184da3, n_IS_CHAR_IN_ANY_CAR},
{0x71755e9b, n_GET_MAX_WANTED_LEVEL},
{0x71a52973, n_nothing},
{0x71b81de7, n_nothing},
{0x71c91921, n_STOP_PLAYBACK_RECORDED_CAR},
{0x720e7ea6, n_NEW_MOBILE_PHONE_CALL},
{0x72297cdc, n_SET_CAM_INTERP_STYLE_CORE},
{0x725654f4, n_TASK_SIT_DOWN_ON_NEAREST_OBJECT},
{0x728c1cc0, n_SET_INSTANT_WIDESCREEN_BORDERS},
{0x72ae63c8, n_TASK_SWAP_WEAPON},
{0x72bf79f1, n_TASK_DUCK},
{0x72e93e13, n_SET_CAM_ATTACH_OFFSET},
{0x72ef466e, n_nothing},
{0x7305301d, n_APPLY_FORCE_TO_PED},
{0x73700561, n_IS_SCREEN_FADING},
{0x737f24f9, n_GET_OFFSET_FROM_CHAR_IN_WORLD_COORDS},
{0x7381337a, n_TASK_SMART_FLEE_POINT},
{0x73b01573, n_PRINT_NOW},
{0x73cb1489, n_nothing},
{0x73d3504a, n_WARP_CHAR_INTO_CAR},
{0x73e911e8, n_nothing},
{0x743f30b3, n_TASK_USE_NEAREST_SCENARIO_TO_POS},
{0x74576e37, n_FREEZE_CHAR_POSITION_AND_DONT_LOAD_COLLISION},
{0x746744d1, n_SET_CAM_ROT},
{0x74824ada, n_nothing},
{0x748b78b6, n_SET_TEXT_RIGHT_JUSTIFY},
{0x74c14d31, n_GET_SCRIPT_TASK_STATUS},
{0x74c626eb, n_GENERATE_RANDOM_FLOAT_IN_RANGE},
{0x74ec7580, n_GET_CHAR_WEAPON_IN_SLOT},
{0x75080482, n_ADD_LINE_TO_CONVERSATION},
{0x751967fd, n_nothing},
{0x75353ea4, n_TASK_EXTEND_ROUTE},
{0x75363bb5, n_nothing},
{0x754d0fc4, n_nothing},
{0x75533e74, n_TASK_PLAY_ANIM_WITH_FLAGS},
{0x75706300, n_TIMERA},
{0x75a648b7, n_ABSI},
{0x75ac2519, n_nothing},
{0x75c51a26, n_CREATE_OBJECT_NO_OFFSET},
{0x75c9772b, n_nothing},
{0x75e40528, n_SET_CAR_HEADING},
{0x760e0a0f, n_TASK_FLUSH_ROUTE},
{0x76181322, n_CEIL},
{0x762301c8, n_SWITCH_PED_TO_ANIMATED},
{0x76247429, n_SET_BLOCKING_OF_NON_TEMPORARY_EVENTS},
{0x763274b7, n_nothing},
{0x764236ce, n_SECUROM_SPOT_CHECK4},
{0x767e5013, n_GET_CHAR_LAST_DAMAGE_BONE},
{0x768b3ac7, n_CREATE_EMERGENCY_SERVICES_CAR},
{0x768f5140, n_nothing},
{0x768f640f, n_nothing},
{0x76901a85, n_GET_CURRENT_BASIC_POLICE_CAR_MODEL},
{0x76eb2878, n_nothing},
{0x76f25b4b, n_SET_CHAR_PROOFS},
{0x771f3d7d, n_SET_CHAR_MELEE_ACTION_FLAG0},
{0x7781290f, n_SWITCH_CAR_SIREN},
{0x779f3ec6, n_nothing},
{0x78300c0c, n_CREATE_GROUP},
{0x787206f8, n_VMAG2},
{0x787f38b5, n_nothing},
{0x788026f4, n_IS_CLOSEST_OBJECT_OF_TYPE_SMASHED_OR_DAMAGED},
{0x78a75ef4, n_LOCATE_CHAR_ON_FOOT_CAR_2D},
{0x78b00cb2, n_ATTACH_CAM_TO_PED},
{0x78d01893, n_nothing},
{0x78dc034e, n_IS_PED_ATTACHED_TO_ANY_CAR},
{0x791d1778, n_GET_OBJECT_HEADING},
{0x7939764f, n_START_MOBILE_PHONE_CALL},
{0x796a6b88, n_nothing},
{0x79bb1d64, n_TASK_CHAR_SLIDE_TO_COORD_AND_PLAY_ANIM},
{0x7a0a1063, n_TASK_DRIVE_POINT_ROUTE_ADVANCED},
{0x7a0b156b, n_IS_PED_RETREATING},
{0x7a422e14, n_IS_CAR_A_MISSION_CAR},
{0x7a583068, n_nothing},
{0x7ae52512, n_DOES_CAR_HAVE_ROOF},
{0x7b014306, n_IS_CAR_TOUCHING_CAR},
{0x7b1f0130, n_IS_CHAR_IN_WATER},
{0x7b44224f, n_nothing},
{0x7b567f1a, n_DOES_PICKUP_EXIST},
{0x7b6f4b91, n_nothing},
{0x7b75036e, n_IS_CHAR_HEALTH_GREATER},
{0x7b8537f7, n_IS_THIS_MODEL_A_TRAIN},
{0x7b8d68e7, n_SET_ROUTE},
{0x7bbf3625, n_REMOVE_BLIP},
{0x7bde2caf, n_nothing},
{0x7bfb484f, n_TASK_LEAVE_CAR_IMMEDIATELY},
{0x7c156670, n_nothing},
{0x7c515b18, n_CLEAR_SMALL_PRINTS},
{0x7c671162, n_ADD_BLIP_FOR_CONTACT},
{0x7c7b1237, n_nothing},
{0x7ca5476a, n_ROUND},
{0x7ca8382b, n_FREEZE_OBJECT_POSITION},
{0x7cae2557, n_nothing},
{0x7ce83a30, n_nothing},
{0x7cf256d0, n_nothing},
{0x7cfc39cb, n_SET_CHAR_WILL_LEAVE_CAR_IN_COMBAT},
{0x7d037b40, n_IS_CHAR_IN_CAR},
{0x7d3c3c9d, n_nothing},
{0x7d591ead, n_IS_CHAR_IN_ANGLED_AREA_2D},
{0x7d675993, n_GET_CHAR_MONEY},
{0x7d76127f, n_IS_CHAR_MALE},
{0x7da237bc, n_DELETE_MISSION_TRAIN},
{0x7da4736d, n_IS_WANTED_LEVEL_GREATER},
{0x7dc061f5, n_nothing},
{0x7dd91295, n_nothing},
{0x7df26c8c, n_GET_CUTSCENE_TIME},
{0x7e2868d4, n_CREATE_PICKUP},
{0x7e3a7e2a, n_nothing},
{0x7e657b56, n_nothing},
{0x7e81412a, n_ATTACH_OBJECT_TO_CAR},
{0x7e8c7096, n_IS_XBOX360_VERSION},
{0x7e9e02e1, n_SET_PLAYER_INVINCIBLE},
{0x7eac3387, n_IS_CAM_PROPAGATING},
{0x7ed774fe, n_CLEAR_SEQUENCE_TASK},
{0x7eed364b, n_TASK_DIE},
{0x7efb5077, n_FORCE_WEATHER},
{0x7f0040de, n_nothing},
{0x7f206a7f, n_IS_PED_LOOKING_AT_PED},
{0x7f371477, n_IS_CHAR_IN_AREA_2D},
{0x7f483739, n_nothing},
{0x7f5d69c4, n_ADD_FOLLOW_NAVMESH_TO_PHONE_TASK},
{0x7f71342d, n_DELETE_CAR},
{0x7f7b4fc5, n_nothing},
{0x7f861e46, n_GET_TRAIN_CARRIAGE},
{0x7f8d3dd9, n_GET_OFFSET_FROM_CAR_IN_WORLD_COORDS},
{0x7fa763e8, n_IS_CHAR_IN_FLYING_VEHICLE},
{0x7fbc713e, n_IS_POINT_OBSCURED_BY_A_MISSION_ENTITY},
{0x7fc96dd5, n_CLEAR_CHAR_SECONDARY_TASK},
{0x7ff21081, n_IS_BUTTON_PRESSED},
};
const int nativeCount = sizeof nativeTable / sizeof *nativeTable;
