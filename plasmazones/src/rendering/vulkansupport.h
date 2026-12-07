// SPDX-FileCopyrightText: 2026 Phosphor Works Team
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "common/engineruntimenamespace.h"

#include <QVersionNumber>
#include <QVulkanInstance>

Q_DECLARE_METATYPE(QVulkanInstance*)

#include <QString>
#include <QStringList>
#include <QVariantMap>

#include <optional>

class QGuiApplication;

namespace PlasmaZones {

// Shared property name for passing the QVulkanInstance* between main.cpp and OverlayService.
// Using a constant avoids silent nullptr from typos on either side.
// inline constexpr ensures a single definition across all TUs (C++17).
inline constexpr const char* PVulkanInstanceProperty = "_p_vulkanInstance";

// Minimum Vulkan API version required by PlasmaZones.
// Vulkan 1.1 guarantees SPIR-V 1.3 support per the Vulkan spec appendix.
inline const QVersionNumber PVulkanApiVersion = QVersionNumber(1, 1);

/**
 * Apply the Rendering.Gpu preference through the driver loaders' environment.
 * Call BEFORE QGuiApplication construction, so that every loader that the
 * platform plugin opens sees it.
 *
 * Sets DRI_PRIME to the configured "vendor:device" hex pair, after it
 * verifies the pair against the machine's DRM render nodes (a stale pin
 * warns and leaves the driver default instead of exporting a dead tag).
 * Mesa's device-select Vulkan layer reads DRI_PRIME and puts that device
 * first. When the selected vendor is NVIDIA, it also exports the proprietary
 * stack's equivalents (__NV_PRIME_RENDER_OFFLOAD, which NVIDIA's Vulkan layer
 * reads, and the GLX vendor pick), because that stack ignores DRI_PRIME. When
 * the vendor is NOT NVIDIA, it clears an inherited session-wide
 * __NV_PRIME_RENDER_OFFLOAD, so that it cannot override the pin. No-op when
 * the preference is "auto" or DRI_PRIME is already set in the environment (a
 * pre-set value outranks the config).
 *
 * createAndRegisterVulkanInstance() then pins the same device by index. The
 * index comes from an enumeration of this process, which these variables
 * already order, so the two picks cannot disagree. Called by the daemon main
 * only. The standalone settings app applies no GPU pin, so its in-app shader
 * preview is advisory rather than daemon-identical.
 *
 * @param gpuDevice  Normalized preference ("auto" or "vendor:device" hex)
 */
void applyGpuPreferenceEnvironment(const QString& gpuDevice);

/**
 * Environment variable NAMES this process exported for the GPU preference
 * (DRI_PRIME, QT_VK_PHYSICAL_DEVICE_INDEX, NVIDIA offload vars). Spawn sites
 * MUST remove these from a child PlasmaZones process's environment: an
 * inherited export trips the child's pre-set-value guards (which cannot
 * distinguish a user's session export from a parent daemon's), freezing the
 * child on this process's stale pin — and QT_VK_PHYSICAL_DEVICE_INDEX is an
 * enumeration index only meaningful to the process that computed it. Only
 * variables this process actually set are listed, so scrubbing with this
 * list preserves genuine user-session overrides. The daemon main
 * publishes the list app-wide as the PGpuExportedVarsProperty dynamic property
 * (core/types/constants.h) for spawn sites outside this link unit.
 */
QStringList exportedGpuPreferenceVariables();

/**
 * Environment variables this process CLEARED for the GPU preference, mapped
 * to their original values (currently only a session-wide
 * __NV_PRIME_RENDER_OFFLOAD when the pinned GPU is not NVIDIA). Spawn sites
 * restore these into a child's environment — the clear is scoped to this
 * process's own rendering and children must see the user's session value.
 * Published as PGpuClearedVarsProperty alongside the exported list.
 */
QVariantMap clearedGpuPreferenceVariables();

/// Why createAndRegisterVulkanInstance() could not give the daemon a Vulkan
/// instance.
enum class VulkanUnavailable {
    /// vkCreateInstance failed: no Vulkan loader, or no driver (ICD) for it.
    NoInstance,
    /// The instance exists but has no usable physical device: no Vulkan
    /// driver for this GPU, or a driver whose version does not match the
    /// loaded kernel module (a driver upgrade without a reboot).
    NoDevice,
};

/// One sentence for the log and the notification: what failed, for @p reason.
QString vulkanUnavailableMessage(VulkanUnavailable reason);

/**
 * Select the Vulkan RHI and create and register the QVulkanInstance, AFTER
 * QGuiApplication construction and BEFORE the first QQuickWindow. The daemon
 * renders through Vulkan only. Sets the instance as a dynamic property on the
 * app for OverlayService retrieval.
 *
 * The instance must have an enumerable physical device. Without one, QRhi
 * finds out only at scene-graph init on the render thread, where QQuickWindow
 * calls qFatal. This check lets main() stop with a clear message instead.
 *
 * When @p gpuDevice is not "auto", the physical devices are enumerated and
 * the one matching the "vendor:device" hex pair is pinned by exporting
 * QT_VK_PHYSICAL_DEVICE_INDEX before any QQuickWindow initializes its
 * scenegraph (Qt's Vulkan RHI honors that variable at device selection). A
 * preference with no matching device logs a warning and leaves Qt's default
 * choice. An index already present in the environment outranks the config.
 *
 * @param vulkanInstance  Pre-allocated QVulkanInstance (must outlive the app)
 * @param app             The running QGuiApplication
 * @param gpuDevice       Normalized Rendering.Gpu preference ("auto" or "vendor:device" hex)
 * @return no value on success, else the reason that Vulkan is not available
 */
std::optional<VulkanUnavailable> createAndRegisterVulkanInstance(QVulkanInstance& vulkanInstance, QGuiApplication& app,
                                                                 const QString& gpuDevice);

} // namespace PlasmaZones
