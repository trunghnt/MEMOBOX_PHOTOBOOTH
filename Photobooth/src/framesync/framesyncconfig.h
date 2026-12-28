#ifndef FRAMESYNCCONFIG_H
#define FRAMESYNCCONFIG_H

#include "serverconfig.h"
#include <array>

namespace FrameSyncConfig {

inline constexpr const char *kBaseUrl = ServerConfig::kBaseUrl;
inline constexpr int kTransferTimeoutMs = ServerConfig::kTransferTimeoutMs;
inline constexpr const char *kTopicsPath = "/api/Topics";
inline constexpr const char *kFramesPath = "/api/Frames";
inline constexpr const char *kLayoutTypeQuery = "layoutType";
inline constexpr const char *kItemsKey = "items";
// Phân trang: backend mặc định pageSize = 10, index bắt đầu từ 0.
inline constexpr const char *kPageIndexQuery = "index";
inline constexpr const char *kPageSizeQuery = "pageSize";
inline constexpr const char *kTotalPagesKey = "totalPages";
inline constexpr int kPageSize = 10;
// GET /api/Frames không có thứ tự mặc định: phải sắp xếp để các trang không trùng/sót.
inline constexpr const char *kSortByQuery = "sortBy";
inline constexpr const char *kFrameSortField = "FrameId";
inline constexpr const char *kTopicId = "topicId";
inline constexpr const char *kTopicName = "topicName";
inline constexpr const char *kTopicLayoutType = "layoutType";
inline constexpr const char *kTopicAvatar = "base64Avatar";
inline constexpr const char *kFrameId = "frameId";
inline constexpr const char *kFrameName = "frameName";
inline constexpr const char *kFrameTopics = "topics";
inline constexpr const char *kFrameSubject = "base64Subject";
inline constexpr const char *kFrameBackground = "base64Background";
inline constexpr const char *kFrameOverlay = "base64Overlay";
inline constexpr const char *kRefTopicId = "topicId";
inline constexpr std::array<int, 3> kLayoutTypes{1, 2, 3};

constexpr int layoutTypeForFrameCut(int frameCut)
{
    return frameCut == 4 ? 1 : frameCut == 8 ? 2 : frameCut == 9 ? 3 : 0;
}

inline constexpr const char *kRootDirName = "Photobooth";
inline constexpr const char *kStagingDirName = ".sync_staging";
inline constexpr const char *kFramesDirName = "frames";
inline constexpr const char *kTopicsDirName = "topics";
inline constexpr const char *kIndexFileName = "index.json";
inline constexpr int kIndexSchemaVersion = 1;
inline constexpr const char *kAvatarFile = "avatar.png";
inline constexpr const char *kSubjectFile = "subject.png";
inline constexpr const char *kBackgroundFile = "background.png";
inline constexpr const char *kOverlayFile = "overlay.png";

}

#endif // FRAMESYNCCONFIG_H
