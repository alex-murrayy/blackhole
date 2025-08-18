#pragma once

// ============================================================================
// Constants used across the project
// Tuned for a reliable first render (grid visible by default).
// ============================================================================

namespace Constants {

// -------------------------------
// Physics
// -------------------------------
constexpr double SPEED_OF_LIGHT         = 299'792'458.0;
constexpr double GRAVITATIONAL_CONSTANT = 6.67430e-11;
constexpr double SOLAR_MASS             = 1.98892e30;
constexpr double SAGITTARIUS_A_MASS     = 4.154e6 * SOLAR_MASS;

// -------------------------------
// Window (pixels)
// -------------------------------
constexpr int WINDOW_WIDTH  = 1280;
constexpr int WINDOW_HEIGHT = 720;

// Used by Engine ctor for initial values; not critical elsewhere.
constexpr float DEFAULT_VIEWPORT_WIDTH  = static_cast<float>(WINDOW_WIDTH);
constexpr float DEFAULT_VIEWPORT_HEIGHT = static_cast<float>(WINDOW_HEIGHT);

// -------------------------------
// Camera
// These values are chosen to guarantee the grid is in view initially.
// -------------------------------
constexpr float DEFAULT_CAMERA_RADIUS = 60.0f;
constexpr float MIN_CAMERA_RADIUS     = 0.5f;     // Allow zooming in much closer
constexpr float MAX_CAMERA_RADIUS     = 200.0f;   // Limit zoom out to keep grid visible

constexpr float CAMERA_ORBIT_SPEED    = 0.005f;
constexpr float CAMERA_ZOOM_SPEED     = 2.0f;     // FIXED: was double w/ float literal; keep as float

constexpr float CAMERA_FOV            = 45.0f;    // Narrower FOV helps visibility

// -------------------------------
// Projection (clip planes)
// Keep near > 0 and far >> near; too extreme ratios can cause precision issues.
// -------------------------------
constexpr float PROJECTION_NEAR = 0.1f;           // FIXED: was 1.0f; 0.1f is safer
constexpr float PROJECTION_FAR  = 1000.0f;        // FIXED: smaller, but plenty for our scene

// -------------------------------
// Grid (world units)
// Smaller spacing + modest size = visible grid around origin.
// Warp offset is 0 for now to avoid pushing the grid out of view.
// -------------------------------
constexpr int   GRID_SIZE       = 100;
constexpr float GRID_SPACING    = 1.0f;           // FIXED: was 10.0f; makes grid dense & visible
constexpr float GRID_WARP_OFFSET= 0.0f;           // FIXED: was 10.0f; start with no displacement

// -------------------------------
// Compute shader output (if/when used)
// -------------------------------
constexpr int COMPUTE_WIDTH  = 1024;
constexpr int COMPUTE_HEIGHT = 1024;

// -------------------------------
// Misc / Performance
// -------------------------------
constexpr int FPS_PRINT_INTERVAL      = 60;
constexpr int VELOCITY_PRINT_INTERVAL = 60;

// -------------------------------
// Scene objects (kept as-is; not critical for grid render)
// -------------------------------
constexpr float STAR_RADIUS = 2e10f;
constexpr int   MAX_OBJECTS = 1000;

constexpr float SAGITTARIUS_A_RADIUS           = 1.2e10f;
constexpr float DISK_INNER_RADIUS_MULTIPLIER   = 3.0f;
constexpr float DISK_OUTER_RADIUS_MULTIPLIER   = 10.0f;
constexpr int   DISK_RAY_COUNT                 = 100;
constexpr float DISK_THICKNESS                 = 1e9f;

} // namespace Constants
