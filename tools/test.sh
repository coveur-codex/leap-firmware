#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
: "${ARDUINOJSON_INCLUDE:?Set this to the ArduinoJson/src directory}"
mkdir -p build/tests
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_reading_catalog.cpp -o build/tests/reading-catalog
build/tests/reading-catalog
c++ -std=c++17 -Wall -Wextra -Werror -I "${ARDUINOGFX_INCLUDE:-tests/font_fakes}" -I LEAP/src tests/test_reading_text.cpp -o build/tests/reading-text
build/tests/reading-text
# Exercise both Arduino stand-ins with the fortification used by Ubuntu runners.
for harness in radio communication; do
  c++ -std=c++17 -O2 -D_FORTIFY_SOURCE=2 -Wall -Wextra -Werror \
    -I "tests/${harness}_fakes" -I "$ARDUINOJSON_INCLUDE" -I LEAP/src \
    tests/test_strlcpy.cpp -o "build/tests/strlcpy-${harness}"
  "build/tests/strlcpy-${harness}"
done
c++ -std=c++17 -Wall -Wextra -Werror -I tests/input_fakes -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_syllable_trainer.cpp LEAP/src/SyllableTrainer.cpp -o build/tests/syllable-trainer
build/tests/syllable-trainer "${@}"
c++ -std=c++17 -Wall -Wextra -Werror -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_notifications.cpp -o build/tests/notifications
build/tests/notifications
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_parental_controls.cpp -o build/tests/parental-controls
build/tests/parental-controls
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_display_text.cpp -o build/tests/display-text
build/tests/display-text
c++ -std=c++17 -Wall -Wextra -Werror -I "${ARDUINOGFX_INCLUDE:-tests/font_fakes}" -I LEAP/src tests/test_heading_text.cpp -o build/tests/heading-text
build/tests/heading-text
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_theme_endpoint.cpp -o build/tests/theme-endpoint
build/tests/theme-endpoint
c++ -std=c++17 -Wall -Wextra -Werror -DARDUINO_ARCH_ESP32 -I tests/communication_fakes -I tests/storage_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_communication_relay.cpp LEAP/src/Communication.cpp -o build/tests/communication-relay
build/tests/communication-relay
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_notification_tone.cpp -o build/tests/notification-tone
build/tests/notification-tone
c++ -std=c++17 -Wall -Wextra -Werror -I tests/audio_fakes -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_audio_notification.cpp LEAP/src/Audio.cpp -o build/tests/audio-notification
build/tests/audio-notification
c++ -std=c++17 -Wall -Wextra -Werror -I tests/storage_fakes -I LEAP/src tests/test_device_config.cpp -o build/tests/device-config
build/tests/device-config
for mode in 0 1; do
  c++ -std=c++17 -Wall -Wextra -Werror -DLEAP_PROVISION_DEVICE=$mode -I tests/storage_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_device_config_boot.cpp LEAP/src/DeviceConfig.cpp -o build/tests/device-config-boot-$mode
  build/tests/device-config-boot-$mode
done
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_crab_journey.cpp -o build/tests/crab-journey
build/tests/crab-journey
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src -I "$ARDUINOJSON_INCLUDE" tests/test_game_selection.cpp -o build/tests/game-selection
build/tests/game-selection
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_local_arcade.cpp -o build/tests/local-arcade
build/tests/local-arcade
c++ -std=c++17 -Wall -Wextra -Werror -I tests/storage_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_storage_snapshot.cpp LEAP/src/Storage.cpp -o build/tests/storage-snapshot
build/tests/storage-snapshot
c++ -std=c++17 -Wall -Wextra -Werror -I tests/storage_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_memory_usage.cpp LEAP/src/Storage.cpp -o build/tests/memory-usage
build/tests/memory-usage
c++ -std=c++17 -Wall -Wextra -Werror -I tests/storage_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_quiz_tracking.cpp LEAP/src/QuizTracking.cpp LEAP/src/Storage.cpp -o build/tests/quiz-tracking
build/tests/quiz-tracking
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_chat_selection.cpp -o build/tests/chat-selection
build/tests/chat-selection
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_maze.cpp -o build/tests/maze
build/tests/maze
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_kitchen.cpp -o build/tests/kitchen
c++ -std=c++17 -Wall -Wextra -Werror -I tests/input_fakes -I tests/game_fakes -I LEAP/src tests/test_kitchen_editor.cpp LEAP/src/KitchenEditor.cpp -o build/tests/kitchen-editor
build/tests/kitchen-editor
build/tests/kitchen
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_weather_icon.cpp -o build/tests/weather-icon
build/tests/weather-icon
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_math_quiz.cpp -o build/tests/math-quiz
build/tests/math-quiz
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src -I "$ARDUINOJSON_INCLUDE" tests/test_quiz_questions.cpp -o build/tests/quiz-questions
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src -I "$ARDUINOJSON_INCLUDE" tests/test_pet_assets.cpp -o build/tests/pet-assets
build/tests/pet-assets
build/tests/quiz-questions
c++ -std=c++17 -Wall -Wextra -Werror -I tests/input_fakes -I LEAP/src tests/test_input.cpp -o build/tests/input
build/tests/input
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_motion_calibration.cpp -o build/tests/motion-calibration
build/tests/motion-calibration
c++ -std=c++17 -Wall -Wextra -Werror -I tests/motion_fakes -I tests/storage_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_motion.cpp LEAP/src/Motion.cpp -o build/tests/motion
build/tests/motion
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_games.cpp -o build/tests/games
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_fall_blocks.cpp -o build/tests/fall-blocks
build/tests/fall-blocks
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I LEAP/src tests/test_rangierwerk.cpp -o build/tests/rangierwerk
build/tests/rangierwerk
c++ -std=c++17 -Wall -Wextra -Werror -I tests/game_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_rangierwerk_protocol.cpp LEAP/src/RangierwerkProtocol.cpp -o build/tests/rangierwerk-protocol
build/tests/rangierwerk-protocol
c++ -std=c++17 -Wall -Wextra -Werror -I tests/communication_fakes -I tests/storage_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src -fsyntax-only LEAP/src/RangierwerkMultiplayer.cpp
c++ -std=c++17 -Wall -Wextra -Werror -I tests/game_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_pond_post.cpp LEAP/src/PondProtocol.cpp -o build/tests/pond-post
build/tests/pond-post
c++ -std=c++17 -Wall -Wextra -Werror -I tests/communication_fakes -I tests/storage_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src -fsyntax-only LEAP/src/PondMultiplayer.cpp
c++ -std=c++17 -Wall -Wextra -Werror -I tests/game_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_game_lifecycle.cpp LEAP/src/Games.cpp LEAP/src/Roulette.cpp LEAP/src/DiceGame.cpp LEAP/src/WaterSortGame.cpp LEAP/src/PondPost.cpp LEAP/src/PondPostDraw.cpp LEAP/src/LocalArcade.cpp LEAP/src/SnakeDraw.cpp LEAP/src/CrabJourneyDraw.cpp LEAP/src/DragonRunDraw.cpp LEAP/src/FallBlocksDraw.cpp LEAP/src/Rangierwerk.cpp LEAP/src/RangierwerkDraw.cpp LEAP/src/KitchenEditor.cpp LEAP/src/MathLab.cpp -o build/tests/game-lifecycle
build/tests/game-lifecycle
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I LEAP/src tests/test_water_sort.cpp -o build/tests/water-sort
build/tests/water-sort
c++ -std=c++17 -Wall -Wextra -Werror -I tests/game_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_chill.cpp LEAP/src/Chill.cpp -o build/tests/chill
build/tests/chill
build/tests/games
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_connect_four.cpp -o build/tests/connect-four
build/tests/connect-four
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_aircraft_map.cpp -o build/tests/aircraft-map
build/tests/aircraft-map
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_storage_recovery.cpp -o build/tests/storage-recovery
build/tests/storage-recovery
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src -I "$ARDUINOJSON_INCLUDE" tests/test_core.cpp -o build/tests/core
build/tests/core "${@}"
python3 tests/test_partitions.py

c++ -std=c++17 -Wall -Wextra -Werror -I tests/game_fakes -I LEAP/src tests/test_dragon_run.cpp LEAP/src/DragonRunDraw.cpp -o build/tests/dragon-run
build/tests/dragon-run
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I LEAP/src tests/test_chill_music.cpp -o build/tests/chill-music
build/tests/chill-music
c++ -std=c++17 -Wall -Wextra -Werror -I tests/photo_fakes -I tests/storage_fakes -I tests/communication_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_chill_photos.cpp LEAP/src/ChillPhotos.cpp -o build/tests/chill-photos
build/tests/chill-photos

c++ -std=c++17 -Wall -Wextra -Werror -I tests/game_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_math_lab.cpp LEAP/src/MathLab.cpp -o build/tests/math-lab
build/tests/math-lab

c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_time_module.cpp -o build/tests/time-module
build/tests/time-module

c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_finance.cpp -o build/tests/finance
build/tests/finance
c++ -std=c++17 -Wall -Wextra -Werror -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_finance_draw.cpp LEAP/src/FinanceDraw.cpp -o build/tests/finance-draw
build/tests/finance-draw

c++ -std=c++17 -Wall -Wextra -Werror -I tests/storage_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_network_profiles.cpp -o build/tests/network-profiles
build/tests/network-profiles

c++ -std=c++17 -Wall -Wextra -Werror -I tests/communication_fakes -I tests/storage_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_snake_multiplayer.cpp LEAP/src/SnakeMultiplayer.cpp LEAP/src/SnakeProtocol.cpp -o build/tests/snake-multiplayer
build/tests/snake-multiplayer

c++ -std=c++17 -Wall -Wextra -Werror -DCONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=1 -I tests/ota_fakes -I tests/communication_fakes -I tests/storage_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_ota.cpp LEAP/src/Ota.cpp -o build/tests/ota
build/tests/ota

c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src -I "$ARDUINOJSON_INCLUDE" tests/test_room_controls.cpp -o build/tests/room-controls
build/tests/room-controls

c++ -std=c++17 -Wall -Wextra -Werror -I tests/communication_fakes -I tests/storage_fakes -I tests/input_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_four_multiplayer.cpp LEAP/src/FourMultiplayer.cpp LEAP/src/FourProtocol.cpp -o build/tests/four-multiplayer
build/tests/four-multiplayer

c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src -I "$ARDUINOJSON_INCLUDE" tests/test_radio_stream.cpp -o build/tests/radio-stream
build/tests/radio-stream
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I LEAP/src tests/test_radio_mp3.cpp -o build/tests/radio-mp3
build/tests/radio-mp3
c++ -std=c++17 -Wall -Wextra -Werror -DARDUINO_ARCH_ESP32 -I tests/audio_fakes -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_audio_radio.cpp LEAP/src/Audio.cpp -o build/tests/audio-radio
build/tests/audio-radio
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I tests/radio_fakes -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_radio_connection.cpp LEAP/src/Radio.cpp -o build/tests/radio-connection
build/tests/radio-connection
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I tests/transport_fakes -I tests/radio_fakes -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_transport_diagnostics.cpp LEAP/src/Transport.cpp -o build/tests/transport-diagnostics
build/tests/transport-diagnostics
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_radio_idle.cpp -o build/tests/radio-idle
build/tests/radio-idle

c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_audio_controls.cpp -o build/tests/audio-controls
build/tests/audio-controls
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I tests/radio_fakes -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_podcast_stream.cpp LEAP/src/Radio.cpp -o build/tests/podcast-stream
build/tests/podcast-stream
c++ -std=c++17 -Wall -Wextra -Werror -I tests/communication_fakes -I tests/storage_fakes -I tests/input_fakes -I tests/radio_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_podcasts.cpp LEAP/src/Podcasts.cpp LEAP/src/PodcastInbox.cpp -o build/tests/podcasts
build/tests/podcasts
c++ -std=c++17 -Wall -Wextra -Werror -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_podcast_protocol.cpp -o build/tests/podcast-protocol
build/tests/podcast-protocol "${@}"
c++ -std=c++17 -Wall -Wextra -Werror -I LEAP/src tests/test_mp3_metadata.cpp -o build/tests/mp3-metadata
build/tests/mp3-metadata
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I tests/radio_fakes -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_mp3_metadata_stream.cpp LEAP/src/Radio.cpp -o build/tests/mp3-metadata-stream
build/tests/mp3-metadata-stream
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I tests/radio_fakes -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_radio_buffer.cpp LEAP/src/Radio.cpp -o build/tests/radio-buffer
build/tests/radio-buffer
c++ -std=c++17 -O2 -D_FORTIFY_SOURCE=2 -Wall -Wextra -Werror -I LEAP/src tests/test_radio_metadata.cpp -o build/tests/radio-metadata
build/tests/radio-metadata
c++ -std=c++17 -O2 -Wall -Wextra -Werror -I tests/radio_fakes -I tests/game_fakes -I "$ARDUINOJSON_INCLUDE" -I LEAP/src tests/test_radio_metadata_stream.cpp LEAP/src/Radio.cpp -o build/tests/radio-metadata-stream
build/tests/radio-metadata-stream
