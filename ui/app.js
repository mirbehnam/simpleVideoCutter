// Simple Video Cutter - Interactive Frontend Script
(() => {
  // DOM Elements
  const dropOverlay = document.getElementById('dropOverlay');
  const emptyState = document.getElementById('emptyState');
  const studioView = document.getElementById('studioView');
  const emptyDropZone = document.getElementById('emptyDropZone');
  const btnOpenVideo = document.getElementById('btnOpenVideo');
  const btnEmptyBrowse = document.getElementById('btnEmptyBrowse');

  // Video & Canvas Elements
  const mainVideo = document.getElementById('mainVideo');
  const thumbWorker = document.getElementById('thumbWorkerVideo');
  const thumbCanvas = document.getElementById('thumbCanvas');
  const playStateBadge = document.getElementById('playStateBadge');

  // Metadata
  const metaFileName = document.getElementById('metaFileName');
  const metaResolution = document.getElementById('metaResolution');
  const metaDuration = document.getElementById('metaDuration');
  const metaSize = document.getElementById('metaSize');

  // Controls
  const btnPlayPause = document.getElementById('btnPlayPause');
  const iconPlay = document.getElementById('iconPlay');
  const iconPause = document.getElementById('iconPause');
  const btnPrevFrame = document.getElementById('btnPrevFrame');
  const btnNextFrame = document.getElementById('btnNextFrame');
  const btnBack1s = document.getElementById('btnBack1s');
  const btnFwd1s = document.getElementById('btnFwd1s');
  const btnJumpStart = document.getElementById('btnJumpStart');
  const btnJumpEnd = document.getElementById('btnJumpEnd');
  const btnLoop = document.getElementById('btnLoop');
  const btnMute = document.getElementById('btnMute');
  const volSlider = document.getElementById('volSlider');
  const timecodeCurrent = document.getElementById('timecodeCurrent');
  const timecodeTotal = document.getElementById('timecodeTotal');

  // Timeline
  const timelineTrack = document.getElementById('timelineTrack');
  const filmstripStrip = document.getElementById('filmstripStrip');
  const shadeLeft = document.getElementById('shadeLeft');
  const shadeRight = document.getElementById('shadeRight');
  const selectionRegion = document.getElementById('selectionRegion');
  const playhead = document.getElementById('playhead');
  const handleStart = document.getElementById('handleStart');
  const handleEnd = document.getElementById('handleEnd');

  // Floating Preview
  const floatingPreview = document.getElementById('floatingPreview');
  const previewBubbleCanvas = document.getElementById('previewBubbleCanvas');
  const previewBubbleRole = document.getElementById('previewBubbleRole');
  const previewBubbleTime = document.getElementById('previewBubbleTime');

  // Cut points & Export
  const inputStartTime = document.getElementById('inputStartTime');
  const inputEndTime = document.getElementById('inputEndTime');
  const btnSetStartCurrent = document.getElementById('btnSetStartCurrent');
  const btnSetEndCurrent = document.getElementById('btnSetEndCurrent');
  const selectedDuration = document.getElementById('selectedDuration');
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
  let currentFileExt = '';
  let customSavePath = '';
  let isLoopingCut = false;
  let activeDragHandle = null; // 'start', 'end', or null
  let isScrubbingTimeline = false;
  let lastExportedPath = '';

  let duration = 0;
  let startSec = 0;
  let endSec = 0;

  // IPC Bridge to C++ Backend
  function postToCpp(payload) {
    if (window.chrome && window.chrome.webview) {
      window.chrome.webview.postMessage(payload);
    } else {
      console.log('[Mock C++ IPC]:', payload);
      // Fallback handlers for browser preview
      handleMockCpp(payload);
    }
  }

  // Time format helper: seconds -> HH:MM:SS.mmm
  function formatTime(seconds) {
    if (isNaN(seconds) || seconds < 0) seconds = 0;
    const hrs = Math.floor(seconds / 3600);
    const mins = Math.floor((seconds % 3600) / 60);
    const secs = Math.floor(seconds % 60);
    const ms = Math.floor((seconds % 1) * 1000);

    const pad = (n, len = 2) => String(n).padStart(len, '0');
    return `${pad(hrs)}:${pad(mins)}:${pad(secs)}.${pad(ms, 3)}`;
  }

  // Parse timecode string "HH:MM:SS.mmm" or seconds
  function parseTime(str) {
    str = String(str).trim();
    if (!isNaN(Number(str))) return parseFloat(str);

    const parts = str.split(':');
    if (parts.length === 3) {
      const h = parseFloat(parts[0]) || 0;
      const m = parseFloat(parts[1]) || 0;
      const s = parseFloat(parts[2]) || 0;
      return h * 3600 + m * 60 + s;
    } else if (parts.length === 2) {
      const m = parseFloat(parts[0]) || 0;
      const s = parseFloat(parts[1]) || 0;
      return m * 60 + s;
    }
    return 0;
  }

  // Update Destination Preview
  function updateDestPreview() {
    if (!currentFilePath) {
      destPreview.textContent = '-';
      return;
    }
    if (customSavePath) {
      destPreview.textContent = customSavePath;
      return;
    }
    let suffix = (inputSuffix.value || '').trim();
    if (!suffix) suffix = '_cut';
    if (!suffix.startsWith('_') && !suffix.startsWith('-')) {
      suffix = '_' + suffix;
    }
    const dotIdx = currentFileName.lastIndexOf('.');
    const stem = dotIdx !== -1 ? currentFileName.substring(0, dotIdx) : currentFileName;
    const ext = dotIdx !== -1 ? currentFileName.substring(dotIdx) : '.mp4';
    const suggestedName = stem + suffix + ext;
    const dir = currentFileDir ? currentFileDir + '\\' : '';
    destPreview.textContent = dir + suggestedName;
    destPreview.title = dir + suggestedName;
  }

  // Load Video File
  function loadVideoFile(filePath, fileObject = null, playablePath = '') {
    currentFilePath = filePath;
    customSavePath = '';
    exportSuccessBox.classList.add('hidden');
    exportProgressBox.classList.add('hidden');

    // Parse path components
    const cleanPath = filePath.replace(/\\/g, '/');
    const parts = cleanPath.split('/');
    currentFileName = parts[parts.length - 1];
    currentFileDir = parts.slice(0, -1).join('\\');

    metaFileName.textContent = currentFileName;
    metaFileName.title = filePath;

    if (fileObject) {
      const sizeMB = (fileObject.size / (1024 * 1024)).toFixed(1);
      metaSize.textContent = `${sizeMB} MB`;
    } else {
      metaSize.textContent = 'آماده';
    }

    // Set video src: file object URL or playablePath or file://
    const playTarget = playablePath || filePath;
    const videoUrl = fileObject ? URL.createObjectURL(fileObject) : 'file:///' + playTarget.replace(/\\/g, '/');
    mainVideo.src = videoUrl;
    thumbWorker.src = videoUrl;

    mainVideo.load();
    thumbWorker.load();

    emptyState.classList.add('hidden');
    studioView.classList.remove('hidden');

    updateDestPreview();
  }

  // Main Video Metadata Loaded
  mainVideo.addEventListener('loadedmetadata', () => {
    duration = mainVideo.duration;
    startSec = 0;
    endSec = duration;

    metaDuration.textContent = formatTime(duration);
    metaResolution.textContent = `${mainVideo.videoWidth} × ${mainVideo.videoHeight}`;
    timecodeTotal.textContent = formatTime(duration);

    inputStartTime.value = formatTime(0);
    inputEndTime.value = formatTime(duration);
    updateSelectionUI();

    // Generate timeline filmstrip
    generateFilmstripThumbnails();
  });

  // Main Video Time Update
  mainVideo.addEventListener('timeupdate', () => {
    const curr = mainVideo.currentTime;
    timecodeCurrent.textContent = formatTime(curr);

    // Update playhead position
    if (duration > 0) {
      const pct = (curr / duration) * 100;
      playhead.style.left = `${pct}%`;
    }

    // Handle loop cut mode
    if (isLoopingCut && curr >= endSec) {
      mainVideo.currentTime = startSec;
      mainVideo.play();
    }
  });

  // Play / Pause handling
  function togglePlay() {
    if (mainVideo.paused) {
      if (mainVideo.currentTime >= endSec) {
        mainVideo.currentTime = startSec;
      }
      mainVideo.play();
      iconPlay.classList.add('hidden');
      iconPause.classList.remove('hidden');
    } else {
      mainVideo.pause();
      iconPlay.classList.remove('hidden');
      iconPause.classList.add('hidden');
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

  // Frame and 1s Stepping
  const FRAME_STEP = 1 / 30; // 30 FPS estimate
  btnPrevFrame.addEventListener('click', () => {
    mainVideo.pause();
    mainVideo.currentTime = Math.max(0, mainVideo.currentTime - FRAME_STEP);
  });

  btnNextFrame.addEventListener('click', () => {
    mainVideo.pause();
    mainVideo.currentTime = Math.min(duration, mainVideo.currentTime + FRAME_STEP);
  });

  btnBack1s.addEventListener('click', () => {
    mainVideo.currentTime = Math.max(0, mainVideo.currentTime - 1.0);
  });

  btnFwd1s.addEventListener('click', () => {
    mainVideo.currentTime = Math.min(duration, mainVideo.currentTime + 1.0);
  });

  btnJumpStart.addEventListener('click', () => {
    mainVideo.currentTime = startSec;
  });

  btnJumpEnd.addEventListener('click', () => {
    mainVideo.currentTime = endSec;
  });

  btnLoop.addEventListener('click', () => {
    isLoopingCut = !isLoopingCut;
    btnLoop.classList.toggle('active', isLoopingCut);
  });

  volSlider.addEventListener('input', (e) => {
    mainVideo.volume = parseFloat(e.target.value);
    mainVideo.muted = false;
  });

  btnMute.addEventListener('click', () => {
    mainVideo.muted = !mainVideo.muted;
    btnMute.classList.toggle('active', mainVideo.muted);
  });

  // Update Selection Range UI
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
  }

  // Set In/Out Points to Current Video Time
  btnSetStartCurrent.addEventListener('click', () => {
    const cur = mainVideo.currentTime;
    if (cur < endSec) {
      startSec = cur;
      updateSelectionUI();
    }
  });

  btnSetEndCurrent.addEventListener('click', () => {
    const cur = mainVideo.currentTime;
    if (cur > startSec) {
      endSec = cur;
      updateSelectionUI();
    }
  });

  // Manual time input changes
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

  // ==========================================================
  // FILMSTRIP THUMBNAILS GENERATOR
  // ==========================================================
  async function generateFilmstripThumbnails() {
    filmstripStrip.innerHTML = '';
    if (duration <= 0) return;

    const NUM_THUMBS = 14;
    const interval = duration / (NUM_THUMBS + 1);

    // Pre-create placeholder canvas elements
    const canvases = [];
    for (let i = 0; i < NUM_THUMBS; i++) {
      const c = document.createElement('canvas');
      c.className = 'filmstrip-thumb';
      c.width = 160;
      c.height = 90;
      filmstripStrip.appendChild(c);
      canvases.push(c);
    }

    // Sequentially seek and paint thumbnails into each canvas
    for (let i = 0; i < NUM_THUMBS; i++) {
      const targetTime = interval * (i + 0.5);
      await captureFrameAt(thumbWorker, targetTime, canvases[i]);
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

  // ==========================================================
  // FLOATING PREVIEW BUBBLE RENDERING
  // ==========================================================
  let isSeekingBubble = false;
  let bubblePendingTime = null;

  function showFloatingPreview(handleType, timeSec) {
    if (duration <= 0) return;

    floatingPreview.classList.remove('hidden');
    previewBubbleRole.textContent = handleType === 'start' ? 'نقطه شروع (IN)' : 'نقطه پایان (OUT)';
    previewBubbleRole.style.color = handleType === 'start' ? 'var(--accent-green)' : 'var(--accent-rose)';
    previewBubbleTime.textContent = formatTime(timeSec);

    // Calculate handle position in pixels
    const rect = timelineTrack.getBoundingClientRect();
    const pct = (timeSec / duration);
    const handleX = pct * rect.width;

    // Center bubble above the handle
    floatingPreview.style.left = `${handleX}px`;

    // Render snapshot on the bubble canvas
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

  // Handle Hover Tooltip
  handleStart.addEventListener('mouseenter', () => {
    if (!activeDragHandle) showFloatingPreview('start', startSec);
  });
  handleStart.addEventListener('mouseleave', () => {
    if (!activeDragHandle) hideFloatingPreview();
  });

  handleEnd.addEventListener('mouseenter', () => {
    if (!activeDragHandle) showFloatingPreview('end', endSec);
  });
  handleEnd.addEventListener('mouseleave', () => {
    if (!activeDragHandle) hideFloatingPreview();
  });

  // ==========================================================
  // INTERACTIVE TIMELINE SCRUBBING & HANDLE DRAGGING
  // ==========================================================
  function getTimeFromMouseEvent(e) {
    const rect = timelineTrack.getBoundingClientRect();
    const clientX = e.touches ? e.touches[0].clientX : e.clientX;
    let ratio = (clientX - rect.left) / rect.width;
    ratio = Math.max(0, Math.min(1, ratio));
    return ratio * duration;
  }

  // Drag Start Handle
  handleStart.addEventListener('mousedown', (e) => {
    e.stopPropagation();
    activeDragHandle = 'start';
    handleStart.classList.add('dragging');
    showFloatingPreview('start', startSec);
  });

  // Drag End Handle
  handleEnd.addEventListener('mousedown', (e) => {
    e.stopPropagation();
    activeDragHandle = 'end';
    handleEnd.classList.add('dragging');
    showFloatingPreview('end', endSec);
  });

  // Click / Drag on Timeline Track (Scrub Playhead)
  timelineTrack.addEventListener('mousedown', (e) => {
    if (e.target.closest('.cut-handle')) return;
    isScrubbingTimeline = true;
    const time = getTimeFromMouseEvent(e);
    mainVideo.currentTime = time;
  });

  window.addEventListener('mousemove', (e) => {
    if (duration <= 0) return;

    if (activeDragHandle === 'start') {
      let time = getTimeFromMouseEvent(e);
      time = Math.max(0, Math.min(endSec - 0.05, time));
      startSec = time;
      updateSelectionUI();
      mainVideo.currentTime = startSec;
      showFloatingPreview('start', startSec);
    } else if (activeDragHandle === 'end') {
      let time = getTimeFromMouseEvent(e);
      time = Math.max(startSec + 0.05, Math.min(duration, time));
      endSec = time;
      updateSelectionUI();
      mainVideo.currentTime = endSec;
      showFloatingPreview('end', endSec);
    } else if (isScrubbingTimeline) {
      const time = getTimeFromMouseEvent(e);
      mainVideo.currentTime = time;
    }
  });

  window.addEventListener('mouseup', () => {
    if (activeDragHandle) {
      handleStart.classList.remove('dragging');
      handleEnd.classList.remove('dragging');
      activeDragHandle = null;
      hideFloatingPreview();
    }
    isScrubbingTimeline = false;
  });

  // Touch Support
  handleStart.addEventListener('touchstart', (e) => {
    e.stopPropagation();
    activeDragHandle = 'start';
    showFloatingPreview('start', startSec);
  }, { passive: false });

  handleEnd.addEventListener('touchstart', (e) => {
    e.stopPropagation();
    activeDragHandle = 'end';
    showFloatingPreview('end', endSec);
  }, { passive: false });

  // ==========================================================
  // DRAG & DROP HANDLING
  // ==========================================================
  window.addEventListener('dragenter', (e) => {
    e.preventDefault();
    dropOverlay.classList.remove('hidden');
  });

  dropOverlay.addEventListener('dragover', (e) => {
    e.preventDefault();
  });

  dropOverlay.addEventListener('dragleave', (e) => {
    e.preventDefault();
    if (e.relatedTarget === null) {
      dropOverlay.classList.add('hidden');
    }
  });

  dropOverlay.addEventListener('drop', (e) => {
    e.preventDefault();
    dropOverlay.classList.add('hidden');

    if (e.dataTransfer.files && e.dataTransfer.files.length > 0) {
      const file = e.dataTransfer.files[0];
      const filePath = file.path || file.name;
      loadVideoFile(filePath, file);
    }
  });

  // File browse fallback input for browser testing
  const fileInputFallback = document.createElement('input');
  fileInputFallback.type = 'file';
  fileInputFallback.accept = 'video/*';
  fileInputFallback.style.display = 'none';
  document.body.appendChild(fileInputFallback);

  fileInputFallback.addEventListener('change', (e) => {
    if (e.target.files && e.target.files.length > 0) {
      const file = e.target.files[0];
      const path = file.path || file.name;
      loadVideoFile(path, file);
    }
  });

  btnOpenVideo.addEventListener('click', () => {
    if (window.chrome && window.chrome.webview) {
      postToCpp({ action: 'select_file' });
    } else {
      fileInputFallback.click();
    }
  });

  btnEmptyBrowse.addEventListener('click', () => {
    if (window.chrome && window.chrome.webview) {
      postToCpp({ action: 'select_file' });
    } else {
      fileInputFallback.click();
    }
  });

  btnChangeSavePath.addEventListener('click', () => {
    postToCpp({
      action: 'browse_save_path',
      defaultFilename: destPreview.textContent
    });
  });

  // ==========================================================
  // CUT EXECUTION & ACTIONS
  // ==========================================================
  btnExecuteCut.addEventListener('click', () => {
    if (!currentFilePath) return;

    if (endSec <= startSec) {
      alert('نقطه پایان باید بزرگتر از نقطه شروع باشد.');
      return;
    }

    const cutModeSelect = document.getElementById('selectCutMode');
    const cutMode = cutModeSelect ? cutModeSelect.value : 'exact';

    exportSuccessBox.classList.add('hidden');
    exportProgressBox.classList.remove('hidden');
    progressBarFill.style.width = '0%';
    progressPercent.textContent = '0%';
    progressStatusText.textContent = cutMode === 'exact' 
      ? 'در حال برش دقیق فریم به فریم (Exact Frame Cut)...'
      : 'در حال کپی سریع جریان ویدیو (Keyframe Stream Copy)...';

    postToCpp({
      action: 'cut_video',
      inputPath: currentFilePath,
      startTime: startSec,
      endTime: endSec,
      suffix: inputSuffix.value || '_cut',
      customOutputPath: customSavePath,
      cutMode: cutMode
    });
  });

  btnCancelCut.addEventListener('click', () => {
    postToCpp({ action: 'cancel_cut' });
    exportProgressBox.classList.add('hidden');
  });

  btnPlayExported.addEventListener('click', () => {
    if (lastExportedPath) {
      postToCpp({ action: 'open_file', path: lastExportedPath });
    }
  });

  btnOpenFolder.addEventListener('click', () => {
    if (lastExportedPath) {
      postToCpp({ action: 'open_folder', path: lastExportedPath });
    }
  });

  // ==========================================================
  // KEYBOARD SHORTCUTS
  // ==========================================================
  window.addEventListener('keydown', (e) => {
    if (['INPUT', 'TEXTAREA'].includes(document.activeElement.tagName)) return;

    switch (e.code) {
      case 'Space':
        e.preventDefault();
        togglePlay();
        break;
      case 'KeyI':
        e.preventDefault();
        btnSetStartCurrent.click();
        break;
      case 'KeyO':
        e.preventDefault();
        btnSetEndCurrent.click();
        break;
      case 'ArrowLeft':
        e.preventDefault();
        if (e.shiftKey) {
          mainVideo.currentTime = Math.max(0, mainVideo.currentTime - 1.0);
        } else {
          mainVideo.currentTime = Math.max(0, mainVideo.currentTime - FRAME_STEP);
        }
        break;
      case 'ArrowRight':
        e.preventDefault();
        if (e.shiftKey) {
          mainVideo.currentTime = Math.min(duration, mainVideo.currentTime + 1.0);
        } else {
          mainVideo.currentTime = Math.min(duration, mainVideo.currentTime + FRAME_STEP);
        }
        break;
      case 'Home':
        e.preventDefault();
        btnJumpStart.click();
        break;
      case 'End':
        e.preventDefault();
        btnJumpEnd.click();
        break;
      case 'KeyS':
        if (e.ctrlKey) {
          e.preventDefault();
          btnExecuteCut.click();
        }
        break;
    }
  });

  // ==========================================================
  // MESSAGES FROM C++ BACKEND
  // ==========================================================
  if (window.chrome && window.chrome.webview) {
    window.chrome.webview.addEventListener('message', (event) => {
      const data = event.data;
      if (!data) return;

      if (data.action === 'file_selected' && data.filePath) {
        loadVideoFile(data.filePath, null, data.playablePath || '');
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
        progressStatusText.textContent = 'برش ویدیو با موفقیت کامل شد!';
        setTimeout(() => {
          exportProgressBox.classList.add('hidden');
          exportSuccessBox.classList.remove('hidden');
          lastExportedPath = data.outputPath;
          successPathText.textContent = data.outputPath;
          exportSuccessBox.scrollIntoView({ behavior: 'smooth', block: 'nearest' });
        }, 250);
      } else if (data.action === 'cut_error') {
        exportProgressBox.classList.add('hidden');
        alert('خطا در انجام برش ویدیو:\n' + (data.error || 'Unknown error'));
      }
    });
  }

  // Mock handler for browser preview mode
  function handleMockCpp(payload) {
    if (payload.action === 'cut_video') {
      let p = 0;
      const interval = setInterval(() => {
        p += 25;
        progressBarFill.style.width = `${p}%`;
        progressPercent.textContent = `${p}%`;
        if (p >= 100) {
          clearInterval(interval);
          exportProgressBox.classList.add('hidden');
          exportSuccessBox.classList.remove('hidden');
          lastExportedPath = payload.inputPath + '_cut.mp4';
          successPathText.textContent = lastExportedPath;
        }
      }, 300);
    }
  }

})();
