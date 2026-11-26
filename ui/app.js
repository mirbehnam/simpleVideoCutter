// Simple Video Cutter Pro Studio - Interactive Frontend
(() => {
  // DOM Elements
  const dropOverlay = document.getElementById('dropOverlay');
  const toastContainer = document.getElementById('toastContainer');
  const emptyState = document.getElementById('emptyState');
  const studioView = document.getElementById('studioView');
  const btnOpenVideo = document.getElementById('btnOpenVideo');
  const btnEmptyBrowse = document.getElementById('btnEmptyBrowse');

  // Recent & Shortcuts Modal
  const btnRecentMenu = document.getElementById('btnRecentMenu');
  const recentDropdown = document.getElementById('recentDropdown');
  const recentList = document.getElementById('recentList');
  const btnClearRecent = document.getElementById('btnClearRecent');
  const btnShortcuts = document.getElementById('btnShortcuts');
  const shortcutsModal = document.getElementById('shortcutsModal');
  const btnCloseShortcuts = document.getElementById('btnCloseShortcuts');

  // Video & Canvas
  const mainVideo = document.getElementById('mainVideo');
  const thumbWorker = document.getElementById('thumbWorkerVideo');

  // Metadata
  const metaFileName = document.getElementById('metaFileName');
  const metaResolution = document.getElementById('metaResolution');
  const metaFps = document.getElementById('metaFps');
  const metaCodec = document.getElementById('metaCodec');
  const metaDuration = document.getElementById('metaDuration');
  const metaSize = document.getElementById('metaSize');

  // Transport Controls
  const btnPlayPause = document.getElementById('btnPlayPause');
  const iconPlay = document.getElementById('iconPlay');
  const iconPause = document.getElementById('iconPause');
  const btnBack5s = document.getElementById('btnBack5s');
  const btnBack1s = document.getElementById('btnBack1s');
  const btnPrevFrame = document.getElementById('btnPrevFrame');
  const btnNextFrame = document.getElementById('btnNextFrame');
  const btnFwd1s = document.getElementById('btnFwd1s');
  const btnFwd5s = document.getElementById('btnFwd5s');
  const btnJumpStart = document.getElementById('btnJumpStart');
  const btnJumpEnd = document.getElementById('btnJumpEnd');
  const btnLoop = document.getElementById('btnLoop');
  const btnSnapshot = document.getElementById('btnSnapshot');
  const selectSpeed = document.getElementById('selectSpeed');
  const btnMute = document.getElementById('btnMute');
  const volSlider = document.getElementById('volSlider');
  const timecodeCurrent = document.getElementById('timecodeCurrent');
  const timecodeTotal = document.getElementById('timecodeTotal');

  // Timeline & Zoom
  const timelineViewport = document.getElementById('timelineViewport');
  const timelineContainer = document.getElementById('timelineContainer');
  const timelineRuler = document.getElementById('timelineRuler');
  const timelineTrack = document.getElementById('timelineTrack');
  const filmstripStrip = document.getElementById('filmstripStrip');
  const shadeLeft = document.getElementById('shadeLeft');
  const shadeRight = document.getElementById('shadeRight');
  const selectionRegion = document.getElementById('selectionRegion');
  const playhead = document.getElementById('playhead');
  const handleStart = document.getElementById('handleStart');
  const handleEnd = document.getElementById('handleEnd');
  const zoomSlider = document.getElementById('zoomSlider');
  const btnZoomIn = document.getElementById('btnZoomIn');
  const btnZoomOut = document.getElementById('btnZoomOut');
  const zoomBadge = document.getElementById('zoomBadge');
  const btnResetSelection = document.getElementById('btnResetSelection');

  // Floating Preview
  const floatingPreview = document.getElementById('floatingPreview');
  const previewBubbleCanvas = document.getElementById('previewBubbleCanvas');
  const previewBubbleRole = document.getElementById('previewBubbleRole');
  const previewBubbleTime = document.getElementById('previewBubbleTime');

  // Multi-Segment Queue
  const btnAddSegment = document.getElementById('btnAddSegment');
  const segmentsBar = document.getElementById('segmentsBar');
  const segmentsCount = document.getElementById('segmentsCount');
  const segmentsList = document.getElementById('segmentsList');
  const btnClearSegments = document.getElementById('btnClearSegments');
  const btnExportAllSegments = document.getElementById('btnExportAllSegments');

  // Cut points & Export
  const inputStartTime = document.getElementById('inputStartTime');
  const inputEndTime = document.getElementById('inputEndTime');
  const btnStartMinusFrame = document.getElementById('btnStartMinusFrame');
  const btnStartPlusFrame = document.getElementById('btnStartPlusFrame');
  const btnEndMinusFrame = document.getElementById('btnEndMinusFrame');
  const btnEndPlusFrame = document.getElementById('btnEndPlusFrame');
  const btnSetStartCurrent = document.getElementById('btnSetStartCurrent');
  const btnSetEndCurrent = document.getElementById('btnSetEndCurrent');
  const selectedDuration = document.getElementById('selectedDuration');
  const selectedPercentTip = document.getElementById('selectedPercentTip');

  const selectOutputFormat = document.getElementById('selectOutputFormat');
  const selectQuality = document.getElementById('selectQuality');
  const qualityOptionWrap = document.getElementById('qualityOptionWrap');
  const muteOptionWrap = document.getElementById('muteOptionWrap');
  const chkMuteAudio = document.getElementById('chkMuteAudio');
  const inputSuffix = document.getElementById('inputSuffix');
  const destPreview = document.getElementById('destPreview');
  const btnChangeSavePath = document.getElementById('btnChangeSavePath');
  const btnExecuteCut = document.getElementById('btnExecuteCut');

  // Progress & Success
  const exportProgressBox = document.getElementById('exportProgressBox');
  const progressStatusText = document.getElementById('progressStatusText');
  const progressPercent = document.getElementById('progressPercent');
  const progressBarFill = document.getElementById('progressBarFill');
  const btnCancelCut = document.getElementById('btnCancelCut');
  const exportSuccessBox = document.getElementById('exportSuccessBox');
  const successPathText = document.getElementById('successPathText');
  const btnPlayExported = document.getElementById('btnPlayExported');
  const btnOpenFolder = document.getElementById('btnOpenFolder');

  // App State
  let currentFilePath = '';
  let currentFileDir = '';
  let currentFileName = '';
  let customSavePath = '';
  let isLoopingCut = false;
  let activeDragHandle = null; // 'start' | 'end' | null
  let isScrubbingTimeline = false;
  let lastExportedPath = '';
  let detectedFps = 30;
  let duration = 0;
  let startSec = 0;
  let endSec = 0;
  let timelineZoom = 1;
  let segments = [];
  let batchQueue = [];
  let batchTotal = 0;

  const RECENT_KEY = 'svc_recent_files_v1';

  // Toast Helper
  function showToast(msg, durationMs = 2800) {
    const el = document.createElement('div');
    el.className = 'toast';
    el.textContent = msg;
    toastContainer.appendChild(el);
    setTimeout(() => {
      el.style.opacity = '0';
      el.style.transition = 'opacity 0.25s';
      setTimeout(() => el.remove(), 250);
    }, durationMs);
  }

  // IPC Bridge
  function postToCpp(payload) {
    if (window.chrome && window.chrome.webview) {
      window.chrome.webview.postMessage(payload);
    } else {
      console.log('[Mock IPC]:', payload);
    }
  }

  // Time formatting
  function formatTime(seconds) {
    if (isNaN(seconds) || seconds < 0) seconds = 0;
    const hrs = Math.floor(seconds / 3600);
    const mins = Math.floor((seconds % 3600) / 60);
    const secs = Math.floor(seconds % 60);
    const ms = Math.floor((seconds % 1) * 1000);
    const pad = (n, len = 2) => String(n).padStart(len, '0');
    return `${pad(hrs)}:${pad(mins)}:${pad(secs)}.${pad(ms, 3)}`;
  }

  function formatShortTime(seconds) {
    if (isNaN(seconds) || seconds < 0) seconds = 0;
    const mins = Math.floor(seconds / 60);
    const secs = Math.floor(seconds % 60);
    return `${String(mins).padStart(2, '0')}:${String(secs).padStart(2, '0')}`;
  }

  function parseTime(str) {
    str = String(str).trim();
    if (!isNaN(Number(str))) return parseFloat(str);
    const parts = str.split(':');
    if (parts.length === 3) {
      return (parseFloat(parts[0]) || 0) * 3600 + (parseFloat(parts[1]) || 0) * 60 + (parseFloat(parts[2]) || 0);
    } else if (parts.length === 2) {
      return (parseFloat(parts[0]) || 0) * 60 + (parseFloat(parts[1]) || 0);
    }
    return 0;
  }

  // Recent Files Management
  function getRecentFiles() {
    try {
      return JSON.parse(localStorage.getItem(RECENT_KEY) || '[]');
    } catch { return []; }
  }

  function addRecentFile(filePath) {
    if (!filePath || filePath.indexOf('\\') === -1 && filePath.indexOf('/') === -1) return;
    let list = getRecentFiles().filter(p => p !== filePath);
    list.unshift(filePath);
    if (list.length > 8) list = list.slice(0, 8);
    localStorage.setItem(RECENT_KEY, JSON.stringify(list));
    renderRecentList();
  }

  function renderRecentList() {
    const list = getRecentFiles();
    recentList.innerHTML = '';
    if (list.length === 0) {
      recentList.innerHTML = '<div class="recent-empty">موردی ثبت نشده است</div>';
      return;
    }
    list.forEach(path => {
      const parts = path.replace(/\\/g, '/').split('/');
      const name = parts[parts.length - 1];
      const item = document.createElement('div');
      item.className = 'recent-item';
      item.innerHTML = `<div class="recent-name">${name}</div><div class="recent-path">${path}</div>`;
      item.addEventListener('click', () => {
        recentDropdown.classList.add('hidden');
        loadVideoFile(path);
      });
      recentList.appendChild(item);
    });
  }

  btnRecentMenu.addEventListener('click', (e) => {
    e.stopPropagation();
    renderRecentList();
    recentDropdown.classList.toggle('hidden');
  });

  btnClearRecent.addEventListener('click', (e) => {
    e.stopPropagation();
    localStorage.removeItem(RECENT_KEY);
    renderRecentList();
  });

  window.addEventListener('click', (e) => {
    if (!e.target.closest('.recent-dropdown-wrap')) {
      recentDropdown.classList.add('hidden');
    }
  });

  // Shortcuts Modal
  btnShortcuts.addEventListener('click', () => shortcutsModal.classList.remove('hidden'));
  btnCloseShortcuts.addEventListener('click', () => shortcutsModal.classList.add('hidden'));
  shortcutsModal.addEventListener('click', (e) => {
    if (e.target === shortcutsModal) shortcutsModal.classList.add('hidden');
  });

  // Destination Preview
  function updateDestPreview() {
    if (!currentFilePath) {
      destPreview.textContent = '-';
      return;
    }
    if (customSavePath) {
      destPreview.textContent = customSavePath;
      destPreview.title = customSavePath;
      return;
    }
    let suffix = (inputSuffix.value || '').trim();
    if (!suffix) suffix = '_cut';
    if (!suffix.startsWith('_') && !suffix.startsWith('-')) suffix = '_' + suffix;

    const fmt = selectOutputFormat.value;
    const dotIdx = currentFileName.lastIndexOf('.');
    const stem = dotIdx !== -1 ? currentFileName.substring(0, dotIdx) : currentFileName;
    let ext = dotIdx !== -1 ? currentFileName.substring(dotIdx) : '.mp4';
    if (fmt === 'audio') ext = '.mp3';
    else if (fmt === 'gif') ext = '.gif';

    const full = (currentFileDir ? currentFileDir + '\\' : '') + stem + suffix + ext;
    destPreview.textContent = full;
    destPreview.title = full;
  }

  selectOutputFormat.addEventListener('change', () => {
    const fmt = selectOutputFormat.value;
    qualityOptionWrap.classList.toggle('hidden', fmt !== 'video');
    muteOptionWrap.classList.toggle('hidden', fmt !== 'video');
    customSavePath = '';
    updateDestPreview();
  });

  // Load Video File
  function loadVideoFile(filePath, fileObject = null, playablePath = '') {
    currentFilePath = filePath;
    customSavePath = '';
    segments = [];
    renderSegments();
    exportSuccessBox.classList.add('hidden');
    exportProgressBox.classList.add('hidden');

    const cleanPath = filePath.replace(/\\/g, '/');
    const parts = cleanPath.split('/');
    currentFileName = parts[parts.length - 1];
    currentFileDir = parts.slice(0, -1).join('\\');

    metaFileName.textContent = currentFileName;
    metaFileName.title = filePath;
    metaFps.textContent = '...';
    metaCodec.textContent = '...';

    if (fileObject) {
      metaSize.textContent = `${(fileObject.size / (1024 * 1024)).toFixed(2)} MB`;
    } else {
      metaSize.textContent = '...';
    }

    const playTarget = playablePath || filePath;
    const videoUrl = fileObject ? URL.createObjectURL(fileObject) : 'file:///' + playTarget.replace(/\\/g, '/');
    mainVideo.src = videoUrl;
    thumbWorker.src = videoUrl;

    mainVideo.load();
    thumbWorker.load();

    emptyState.classList.add('hidden');
    studioView.classList.remove('hidden');

    setTimelineZoom(1);
    updateDestPreview();
    addRecentFile(filePath);

    // Fetch rich metadata from C++ ffprobe
    postToCpp({ action: 'get_metadata', inputPath: filePath });
  }

  // Video Metadata Loaded
  mainVideo.addEventListener('loadedmetadata', () => {
    duration = mainVideo.duration;
    startSec = 0;
    endSec = duration;

    metaDuration.textContent = formatTime(duration);
    metaResolution.textContent = `${mainVideo.videoWidth} × ${mainVideo.videoHeight}`;
    timecodeTotal.textContent = formatTime(duration);

    updateSelectionUI();
    renderRuler();
    generateFilmstripThumbnails();
  });

  // Video Time Update
  mainVideo.addEventListener('timeupdate', () => {
    const curr = mainVideo.currentTime;
    timecodeCurrent.textContent = formatTime(curr);

    if (duration > 0) {
      playhead.style.left = `${(curr / duration) * 100}%`;
    }

    if (isLoopingCut && curr >= endSec) {
      mainVideo.currentTime = startSec;
      mainVideo.play();
    }
  });

  // Play / Pause
  function togglePlay() {
    if (mainVideo.paused) {
      if (mainVideo.currentTime >= endSec) mainVideo.currentTime = startSec;
      mainVideo.play();
    } else {
      mainVideo.pause();
    }
  }

  btnPlayPause.addEventListener('click', togglePlay);
  mainVideo.addEventListener('click', togglePlay);

  mainVideo.addEventListener('play', () => {
    iconPlay.classList.add('hidden');
    iconPause.classList.remove('hidden');
  });
  mainVideo.addEventListener('pause', () => {
    iconPlay.classList.remove('hidden');
    iconPause.classList.add('hidden');
  });

  // Stepping & Speed
  function getFrameStep() {
    return 1 / (detectedFps > 0 ? detectedFps : 30);
  }

  btnPrevFrame.addEventListener('click', () => {
    mainVideo.pause();
    mainVideo.currentTime = Math.max(0, mainVideo.currentTime - getFrameStep());
  });
  btnNextFrame.addEventListener('click', () => {
    mainVideo.pause();
    mainVideo.currentTime = Math.min(duration, mainVideo.currentTime + getFrameStep());
  });
  btnBack1s.addEventListener('click', () => { mainVideo.currentTime = Math.max(0, mainVideo.currentTime - 1); });
  btnFwd1s.addEventListener('click', () => { mainVideo.currentTime = Math.min(duration, mainVideo.currentTime + 1); });
  btnBack5s.addEventListener('click', () => { mainVideo.currentTime = Math.max(0, mainVideo.currentTime - 5); });
  btnFwd5s.addEventListener('click', () => { mainVideo.currentTime = Math.min(duration, mainVideo.currentTime + 5); });

  btnJumpStart.addEventListener('click', () => { mainVideo.currentTime = startSec; });
  btnJumpEnd.addEventListener('click', () => { mainVideo.currentTime = endSec; });

  btnLoop.addEventListener('click', () => {
    isLoopingCut = !isLoopingCut;
    btnLoop.classList.toggle('active', isLoopingCut);
  });

  selectSpeed.addEventListener('change', () => {
    mainVideo.playbackRate = parseFloat(selectSpeed.value) || 1;
  });

  volSlider.addEventListener('input', (e) => {
    mainVideo.volume = parseFloat(e.target.value);
    mainVideo.muted = false;
    btnMute.classList.remove('active');
  });

  btnMute.addEventListener('click', () => {
    mainVideo.muted = !mainVideo.muted;
    btnMute.classList.toggle('active', mainVideo.muted);
  });

  btnSnapshot.addEventListener('click', () => {
    if (!currentFilePath) return;
    postToCpp({
      action: 'capture_frame',
      inputPath: currentFilePath,
      timeSec: mainVideo.currentTime
    });
  });

  // Timeline Zoom & Ruler
  function setTimelineZoom(z) {
    timelineZoom = Math.max(1, Math.min(5, z));
    zoomSlider.value = timelineZoom;
    zoomBadge.textContent = `${timelineZoom.toFixed(1)}x`;
    timelineContainer.style.width = `${timelineZoom * 100}%`;
    renderRuler();
  }

  zoomSlider.addEventListener('input', (e) => setTimelineZoom(parseFloat(e.target.value)));
  btnZoomIn.addEventListener('click', () => setTimelineZoom(timelineZoom + 0.5));
  btnZoomOut.addEventListener('click', () => setTimelineZoom(timelineZoom - 0.5));

  btnResetSelection.addEventListener('click', () => {
    if (duration <= 0) return;
    startSec = 0;
    endSec = duration;
    updateSelectionUI();
    showToast('محدوده کات به کل ویدیو بازنشانی شد');
  });

  function renderRuler() {
    timelineRuler.innerHTML = '';
    if (duration <= 0) return;
    const tickCount = Math.max(8, Math.floor(10 * timelineZoom));
    for (let i = 0; i <= tickCount; i++) {
      const pct = (i / tickCount) * 100;
      const tick = document.createElement('div');
      tick.className = i % 2 === 0 ? 'ruler-tick major' : 'ruler-tick';
      tick.style.left = `${pct}%`;
      timelineRuler.appendChild(tick);

      if (i % 2 === 0 && i > 0 && i < tickCount) {
        const lbl = document.createElement('span');
        lbl.className = 'ruler-label';
        lbl.style.left = `${pct}%`;
        lbl.textContent = formatShortTime((i / tickCount) * duration);
        timelineRuler.appendChild(lbl);
      }
    }
  }

  // Selection Range & Nudge
  function updateSelectionUI() {
    if (duration <= 0) return;
    const startPct = (startSec / duration) * 100;
    const endPct = (endSec / duration) * 100;

    handleStart.style.left = `${startPct}%`;
    handleEnd.style.left = `${endPct}%`;
    shadeLeft.style.width = `${startPct}%`;
    shadeRight.style.width = `${100 - endPct}%`;
    selectionRegion.style.left = `${startPct}%`;
    selectionRegion.style.width = `${endPct - startPct}%`;

    inputStartTime.value = formatTime(startSec);
    inputEndTime.value = formatTime(endSec);

    const diff = Math.max(0, endSec - startSec);
    selectedDuration.textContent = formatTime(diff);
    const pctSelected = duration > 0 ? ((diff / duration) * 100).toFixed(0) : 0;
    selectedPercentTip.textContent = `${pctSelected}% از کل ویدیو | برش دقیق فریم به فریم`;
  }

  btnSetStartCurrent.addEventListener('click', () => {
    if (mainVideo.currentTime < endSec) {
      startSec = mainVideo.currentTime;
      updateSelectionUI();
    }
  });
  btnSetEndCurrent.addEventListener('click', () => {
    if (mainVideo.currentTime > startSec) {
      endSec = mainVideo.currentTime;
      updateSelectionUI();
    }
  });

  btnStartMinusFrame.addEventListener('click', () => {
    startSec = Math.max(0, startSec - getFrameStep());
    updateSelectionUI();
    mainVideo.currentTime = startSec;
  });
  btnStartPlusFrame.addEventListener('click', () => {
    startSec = Math.min(endSec - 0.05, startSec + getFrameStep());
    updateSelectionUI();
    mainVideo.currentTime = startSec;
  });
  btnEndMinusFrame.addEventListener('click', () => {
    endSec = Math.max(startSec + 0.05, endSec - getFrameStep());
    updateSelectionUI();
    mainVideo.currentTime = endSec;
  });
  btnEndPlusFrame.addEventListener('click', () => {
    endSec = Math.min(duration, endSec + getFrameStep());
    updateSelectionUI();
    mainVideo.currentTime = endSec;
  });

  inputStartTime.addEventListener('change', () => {
    const val = parseTime(inputStartTime.value);
    if (val >= 0 && val < endSec) {
      startSec = val;
      updateSelectionUI();
      mainVideo.currentTime = startSec;
    } else {
      inputStartTime.value = formatTime(startSec);
    }
  });
  inputEndTime.addEventListener('change', () => {
    const val = parseTime(inputEndTime.value);
    if (val > startSec && val <= duration) {
      endSec = val;
      updateSelectionUI();
      mainVideo.currentTime = endSec;
    } else {
      inputEndTime.value = formatTime(endSec);
    }
  });

  inputSuffix.addEventListener('input', updateDestPreview);

  // Multi-Segment List
  function renderSegments() {
    segmentsCount.textContent = segments.length;
    segmentsBar.classList.toggle('hidden', segments.length === 0);
    segmentsList.innerHTML = '';

    segments.forEach((seg, idx) => {
      const chip = document.createElement('div');
      chip.className = 'segment-chip';
      chip.innerHTML = `
        <span>بخش #${idx + 1}</span>
        <span class="seg-time">${formatShortTime(seg.start)} &rarr; ${formatShortTime(seg.end)}</span>
        <button class="seg-del" title="حذف">&times;</button>
      `;
      chip.addEventListener('click', (e) => {
        if (e.target.classList.contains('seg-del')) {
          segments.splice(idx, 1);
          renderSegments();
          return;
        }
        startSec = seg.start;
        endSec = seg.end;
        updateSelectionUI();
        mainVideo.currentTime = startSec;
      });
      segmentsList.appendChild(chip);
    });
  }

  btnAddSegment.addEventListener('click', () => {
    if (duration <= 0 || endSec <= startSec) return;
    segments.push({ start: startSec, end: endSec });
    renderSegments();
    showToast(`بخش #${segments.length} به لیست برش اضافه شد`);
  });

  btnClearSegments.addEventListener('click', () => {
    segments = [];
    renderSegments();
  });

  btnExportAllSegments.addEventListener('click', () => {
    if (!currentFilePath || segments.length === 0) return;
    batchQueue = segments.map((s, i) => ({
      start: s.start,
      end: s.end,
      suffix: `${inputSuffix.value || '_cut'}_part${i + 1}`
    }));
    batchTotal = batchQueue.length;
    runNextBatchItem();
  });

  function runNextBatchItem() {
    if (batchQueue.length === 0) {
      showToast('✅ تمامی بخش‌های لیست با موفقیت برش داده شدند!');
      return;
    }
    const item = batchQueue.shift();
    const currentIdx = batchTotal - batchQueue.length;
    triggerSingleCut(item.start, item.end, item.suffix, '', `در حال برش بخش ${currentIdx} از ${batchTotal}...`);
  }

  // Filmstrip Generator
  async function generateFilmstripThumbnails() {
    filmstripStrip.innerHTML = '';
    if (duration <= 0) return;
    const NUM_THUMBS = 16;
    const interval = duration / NUM_THUMBS;

    const canvases = [];
    for (let i = 0; i < NUM_THUMBS; i++) {
      const c = document.createElement('canvas');
      c.className = 'filmstrip-thumb';
      c.width = 160;
      c.height = 90;
      filmstripStrip.appendChild(c);
      canvases.push(c);
    }

    for (let i = 0; i < NUM_THUMBS; i++) {
      await captureFrameAt(thumbWorker, interval * (i + 0.5), canvases[i]);
    }
  }

  function captureFrameAt(videoElem, targetSec, targetCanvas) {
    return new Promise((resolve) => {
      const onSeeked = () => {
        videoElem.removeEventListener('seeked', onSeeked);
        const ctx = targetCanvas.getContext('2d');
        ctx.drawImage(videoElem, 0, 0, targetCanvas.width, targetCanvas.height);
        resolve();
      };
      videoElem.addEventListener('seeked', onSeeked);
      videoElem.currentTime = Math.min(duration, Math.max(0, targetSec));
    });
  }

  // Floating Preview Bubble (Viewport-Clamped!)
  let isSeekingBubble = false;
  let bubblePendingTime = null;

  function showFloatingPreview(handleType, timeSec) {
    if (duration <= 0) return;

    floatingPreview.classList.remove('hidden');
    if (handleType === 'start') {
      previewBubbleRole.textContent = 'نقطه شروع (IN)';
      previewBubbleRole.style.color = 'var(--accent-green)';
    } else if (handleType === 'end') {
      previewBubbleRole.textContent = 'نقطه پایان (OUT)';
      previewBubbleRole.style.color = 'var(--accent-rose)';
    } else {
      previewBubbleRole.textContent = 'پیش‌نمایش';
      previewBubbleRole.style.color = 'var(--accent-cyan)';
    }
    previewBubbleTime.textContent = formatTime(timeSec);

    const trackRect = timelineTrack.getBoundingClientRect();
    const pct = timeSec / duration;
    let screenX = trackRect.left + pct * trackRect.width;

    // Clamp horizontally so bubble never clips off screen
    const halfBubble = 86;
    screenX = Math.max(halfBubble + 8, Math.min(window.innerWidth - halfBubble - 8, screenX));

    floatingPreview.style.left = `${screenX}px`;
    floatingPreview.style.top = `${trackRect.top - 122}px`;

    renderBubbleSnapshot(timeSec);
  }

  function hideFloatingPreview() {
    floatingPreview.classList.add('hidden');
  }

  function renderBubbleSnapshot(timeSec) {
    bubblePendingTime = timeSec;
    if (isSeekingBubble) return;
    isSeekingBubble = true;
    const seekTime = bubblePendingTime;
    bubblePendingTime = null;

    captureFrameAt(thumbWorker, seekTime, previewBubbleCanvas).then(() => {
      isSeekingBubble = false;
      if (bubblePendingTime !== null) {
        renderBubbleSnapshot(bubblePendingTime);
      }
    });
  }

  handleStart.addEventListener('mouseenter', () => { if (!activeDragHandle) showFloatingPreview('start', startSec); });
  handleStart.addEventListener('mouseleave', () => { if (!activeDragHandle) hideFloatingPreview(); });
  handleEnd.addEventListener('mouseenter', () => { if (!activeDragHandle) showFloatingPreview('end', endSec); });
  handleEnd.addEventListener('mouseleave', () => { if (!activeDragHandle) hideFloatingPreview(); });

  // Timeline Scrubbing & Handle Dragging
  function getTimeFromMouseEvent(e) {
    const rect = timelineTrack.getBoundingClientRect();
    const clientX = e.touches ? e.touches[0].clientX : e.clientX;
    let ratio = (clientX - rect.left) / rect.width;
    ratio = Math.max(0, Math.min(1, ratio));
    return ratio * duration;
  }

  handleStart.addEventListener('mousedown', (e) => {
    e.stopPropagation();
    activeDragHandle = 'start';
    handleStart.classList.add('dragging');
    showFloatingPreview('start', startSec);
  });

  handleEnd.addEventListener('mousedown', (e) => {
    e.stopPropagation();
    activeDragHandle = 'end';
    handleEnd.classList.add('dragging');
    showFloatingPreview('end', endSec);
  });

  timelineTrack.addEventListener('mousedown', (e) => {
    if (e.target.closest('.cut-handle')) return;
    isScrubbingTimeline = true;
    const time = getTimeFromMouseEvent(e);
    mainVideo.currentTime = time;
    showFloatingPreview('scrub', time);
  });

  window.addEventListener('mousemove', (e) => {
    if (duration <= 0) return;
    if (activeDragHandle === 'start') {
      let time = Math.max(0, Math.min(endSec - 0.05, getTimeFromMouseEvent(e)));
      startSec = time;
      updateSelectionUI();
      mainVideo.currentTime = startSec;
      showFloatingPreview('start', startSec);
    } else if (activeDragHandle === 'end') {
      let time = Math.max(startSec + 0.05, Math.min(duration, getTimeFromMouseEvent(e)));
      endSec = time;
      updateSelectionUI();
      mainVideo.currentTime = endSec;
      showFloatingPreview('end', endSec);
    } else if (isScrubbingTimeline) {
      const time = getTimeFromMouseEvent(e);
      mainVideo.currentTime = time;
      showFloatingPreview('scrub', time);
    }
  });

  window.addEventListener('mouseup', () => {
    if (activeDragHandle || isScrubbingTimeline) {
      handleStart.classList.remove('dragging');
      handleEnd.classList.remove('dragging');
      activeDragHandle = null;
      isScrubbingTimeline = false;
      hideFloatingPreview();
    }
  });

  // Drag & Drop
  window.addEventListener('dragenter', (e) => { e.preventDefault(); dropOverlay.classList.remove('hidden'); });
  dropOverlay.addEventListener('dragover', (e) => e.preventDefault());
  dropOverlay.addEventListener('dragleave', (e) => {
    e.preventDefault();
    if (e.relatedTarget === null) dropOverlay.classList.add('hidden');
  });
  dropOverlay.addEventListener('drop', (e) => {
    e.preventDefault();
    dropOverlay.classList.add('hidden');
    if (e.dataTransfer.files && e.dataTransfer.files.length > 0) {
      const file = e.dataTransfer.files[0];
      loadVideoFile(file.path || file.name, file);
    }
  });

  // File Selection
  const fileInputFallback = document.createElement('input');
  fileInputFallback.type = 'file';
  fileInputFallback.accept = 'video/*';
  fileInputFallback.style.display = 'none';
  document.body.appendChild(fileInputFallback);
  fileInputFallback.addEventListener('change', (e) => {
    if (e.target.files && e.target.files.length > 0) {
      const file = e.target.files[0];
      loadVideoFile(file.path || file.name, file);
    }
  });

  function openPicker() {
    if (window.chrome && window.chrome.webview) postToCpp({ action: 'select_file' });
    else fileInputFallback.click();
  }
  btnOpenVideo.addEventListener('click', openPicker);
  btnEmptyBrowse.addEventListener('click', openPicker);

  btnChangeSavePath.addEventListener('click', () => {
    postToCpp({ action: 'browse_save_path', defaultFilename: destPreview.textContent });
  });

  // Cut Execution
  function triggerSingleCut(sTime, eTime, sfx, customOut, statusLabel = 'در حال برش دقیق فریم به فریم...') {
    exportSuccessBox.classList.add('hidden');
    exportProgressBox.classList.remove('hidden');
    progressBarFill.style.width = '0%';
    progressPercent.textContent = '0%';
    progressStatusText.textContent = statusLabel;

    const fmt = selectOutputFormat.value;
    postToCpp({
      action: 'cut_video',
      inputPath: currentFilePath,
      startTime: sTime,
      endTime: eTime,
      suffix: sfx,
      customOutputPath: customOut,
      muteAudio: chkMuteAudio.checked,
      audioOnly: fmt === 'audio',
      exportGif: fmt === 'gif',
      crf: parseInt(selectQuality.value, 10) || 18
    });
  }

  btnExecuteCut.addEventListener('click', () => {
    if (!currentFilePath) return;
    if (endSec <= startSec) {
      showToast('⚠️ نقطه پایان باید بزرگتر از نقطه شروع باشد.');
      return;
    }
    batchQueue = [];
    triggerSingleCut(startSec, endSec, inputSuffix.value || '_cut', customSavePath);
  });

  btnCancelCut.addEventListener('click', () => {
    batchQueue = [];
    postToCpp({ action: 'cancel_cut' });
    exportProgressBox.classList.add('hidden');
  });

  btnPlayExported.addEventListener('click', () => {
    if (lastExportedPath) postToCpp({ action: 'open_file', path: lastExportedPath });
  });
  btnOpenFolder.addEventListener('click', () => {
    if (lastExportedPath) postToCpp({ action: 'open_folder', path: lastExportedPath });
  });

  // Keyboard Shortcuts
  window.addEventListener('keydown', (e) => {
    if (['INPUT', 'TEXTAREA', 'SELECT'].includes(document.activeElement.tagName)) return;
    switch (e.code) {
      case 'Space': e.preventDefault(); togglePlay(); break;
      case 'KeyI': e.preventDefault(); btnSetStartCurrent.click(); break;
      case 'KeyO': e.preventDefault(); btnSetEndCurrent.click(); break;
      case 'KeyP': e.preventDefault(); btnSnapshot.click(); break;
      case 'ArrowLeft':
        e.preventDefault();
        mainVideo.currentTime = Math.max(0, mainVideo.currentTime - (e.shiftKey ? 1 : getFrameStep()));
        break;
      case 'ArrowRight':
        e.preventDefault();
        mainVideo.currentTime = Math.min(duration, mainVideo.currentTime + (e.shiftKey ? 1 : getFrameStep()));
        break;
      case 'Home': e.preventDefault(); btnJumpStart.click(); break;
      case 'End': e.preventDefault(); btnJumpEnd.click(); break;
      case 'KeyS':
        if (e.ctrlKey) { e.preventDefault(); btnExecuteCut.click(); }
        break;
    }
  });

  // Messages from C++ Backend
  if (window.chrome && window.chrome.webview) {
    window.chrome.webview.addEventListener('message', (event) => {
      const data = event.data;
      if (!data) return;

      if (data.action === 'file_selected' && data.filePath) {
        loadVideoFile(data.filePath, null, data.playablePath || '');
      } else if (data.action === 'metadata_loaded' && data.success) {
        if (data.fileSizeBytes > 0) {
          const mb = data.fileSizeBytes / (1024 * 1024);
          metaSize.textContent = mb >= 1024 ? `${(mb / 1024).toFixed(2)} GB` : `${mb.toFixed(2)} MB`;
        }
        if (data.fps) {
          const f = parseFloat(data.fps);
          if (!isNaN(f) && f > 0) detectedFps = f;
          metaFps.textContent = `${data.fps} fps`;
        }
        const vc = (data.videoCodec || '').toUpperCase();
        const ac = (data.audioCodec || '').toUpperCase();
        if (vc || ac) {
          metaCodec.textContent = ac ? `${vc} / ${ac}` : vc;
        }
      } else if (data.action === 'frame_captured' && data.outputPath) {
        showToast('📸 تصویر فریم فعلی با کیفیت اصلی ذخیره شد!');
        lastExportedPath = data.outputPath;
      } else if (data.action === 'save_path_selected' && data.filePath) {
        customSavePath = data.filePath;
        updateDestPreview();
      } else if (data.action === 'cut_progress') {
        const pct = Math.round(data.percent || 0);
        progressBarFill.style.width = `${pct}%`;
        progressPercent.textContent = `${pct}%`;
        if (data.status) progressStatusText.textContent = data.status;
      } else if (data.action === 'cut_complete') {
        progressBarFill.style.width = '100%';
        progressPercent.textContent = '100%';
        lastExportedPath = data.outputPath;
        if (batchQueue.length > 0) {
          runNextBatchItem();
        } else {
          setTimeout(() => {
            exportProgressBox.classList.add('hidden');
            exportSuccessBox.classList.remove('hidden');
            successPathText.textContent = data.outputPath;
            exportSuccessBox.scrollIntoView({ behavior: 'smooth', block: 'nearest' });
          }, 220);
        }
      } else if (data.action === 'cut_error') {
        batchQueue = [];
        exportProgressBox.classList.add('hidden');
        showToast('❌ خطا: ' + (data.error || 'Unknown error'), 4500);
      }
    });
  }
})();
