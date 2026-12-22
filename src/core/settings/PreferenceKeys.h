// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

namespace mira::core::PreferenceKeys {

// General settings
inline constexpr auto kAppLanguage = "app_language";
inline constexpr auto kTheme = "ytdlnis_theme";
inline constexpr auto kAccent = "theme_accent";
inline constexpr auto kHighContrast = "high_contrast";
inline constexpr auto kPreferredDownloadType = "preferred_download_type";
inline constexpr auto kRememberDownloadType = "remember_download_type";
inline constexpr auto kLastUsedDownloadType = "last_used_download_type";
inline constexpr auto kPreferredHomeScreen = "start_destination";
inline constexpr auto kHideThumbnails = "hide_thumbnails";
inline constexpr auto kShowDownloadCount = "show_download_count";
inline constexpr auto kMinimizeToTray = "minimize_to_tray";
inline constexpr auto kRunOnStartup = "run_on_startup";

// Folder settings
inline constexpr auto kMusicPath = "music_path";
inline constexpr auto kVideoPath = "video_path";
inline constexpr auto kCommandPath = "command_path";
inline constexpr auto kCacheDirectory = "cache_dir";
inline constexpr auto kDownloadArchiveFolder = "download_archive";

// Binary path overrides
inline constexpr auto kYtDlpPath = "ytdlp_path";
inline constexpr auto kFfmpegPath = "ffmpeg_path";

// Downloading settings
inline constexpr auto kShowDownloadCard = "download_card";
inline constexpr auto kQuickDownload = "quick_download";
inline constexpr auto kConcurrentFragments = "concurrent_fragments";
inline constexpr auto kLimitRate = "limit_rate";
inline constexpr auto kUseAria2 = "aria2";
inline constexpr auto kRetries = "retries";
inline constexpr auto kFragmentRetries = "fragment_retries";
inline constexpr auto kCacheDownloads = "cache_downloads";
inline constexpr auto kKeepCache = "keep_cache";
inline constexpr auto kPreventDuplicateDownloads = "prevent_duplicate_downloads";
inline constexpr auto kIncognito = "incognito";
inline constexpr auto kLogDownloads = "log_downloads";
inline constexpr auto kNoPart = "no_part";
inline constexpr auto kBufferSize = "buffer_size";

// Processing settings - Audio
inline constexpr auto kAudioFormat = "audio_format";
inline constexpr auto kAudioQuality = "audio_quality";
inline constexpr auto kAudioBitrate = "audio_bitrate";
inline constexpr auto kFileNameTemplateAudio = "file_name_template_audio";
inline constexpr auto kEmbedThumbnail = "embed_thumbnail";
inline constexpr auto kCropThumbnail = "crop_thumbnail";
inline constexpr auto kPreferredAudioLanguage = "audio_language";

// Processing settings - Video
inline constexpr auto kVideoFormat = "video_format";
inline constexpr auto kVideoQuality = "video_quality";
inline constexpr auto kFileNameTemplate = "file_name_template";
inline constexpr auto kVideoEmbedThumbnail = "video_embed_thumbnail";
inline constexpr auto kAddChapters = "add_chapters";
inline constexpr auto kEmbedSubtitles = "embed_subtitles";
inline constexpr auto kWriteSubtitles = "write_subtitles";
inline constexpr auto kWriteAutoSubtitles = "write_auto_subtitles";
inline constexpr auto kSubsLang = "subs_lang";
inline constexpr auto kSubtitleFormat = "sub_format";
inline constexpr auto kNoKeepSubs = "no_keep_subs";
inline constexpr auto kRecodeVideo = "recode_video";
inline constexpr auto kVideoCompatible = "video_compatible";

// Processing settings - General
inline constexpr auto kWriteThumbnail = "write_thumbnail";
inline constexpr auto kThumbnailFormat = "thumbnail_format";
inline constexpr auto kWriteDescription = "write_description";
inline constexpr auto kEmbedMetadata = "embed_metadata";
inline constexpr auto kRestrictFilenames = "restrict_filenames";
inline constexpr auto kEnableMtime = "mtime";
inline constexpr auto kUseSponsorBlock = "use_sponsorblock";
inline constexpr auto kSponsorBlockFilters = "sponsorblock_filters";
inline constexpr auto kSponsorBlockUrl = "sponsorblock_url";
inline constexpr auto kForceKeyframes = "force_keyframes";
inline constexpr auto kUseFormatSorting = "use_format_sorting";

// Updating settings
inline constexpr auto kYtdlSource = "ytdl_source";

// Advanced settings
inline constexpr auto kUseCookies = "use_cookies";
inline constexpr auto kCookiesBrowser = "cookies_browser";
inline constexpr auto kProxy = "proxy";
inline constexpr auto kForceIpv4 = "force_ipv4";
inline constexpr auto kSocketTimeout = "socket_timeout";
inline constexpr auto kNoCheckCertificates = "no_check_certificates";
inline constexpr auto kUseItemUrlNotPlaylist = "use_itemurl_instead_playlisturl";

} // namespace mira::core::PreferenceKeys
