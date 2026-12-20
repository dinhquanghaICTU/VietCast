(() => {
  const TARGET_SR = 16000;

  const STEPS = [
    {
      id: "gan",
      short: "1. Gần mic",
      label: "hey_vietcast",
      badge: "NHÃN: hey_vietcast (1/4)",
      badgeClass: "",
      title: "Đọc gần mic (20 – 30 cm)",
      desc: "Cầm điện thoại cách miệng 20–30 cm (1 gang tay). Đọc rõ ràng, tốc độ bình thường 5 lần — MỖI LẦN NGHỈ 1.5 – 2 GIÂY (~15 giây).",
      phrase: 'Đọc 5 lần:  "Hey VietCast"   (Hây – Việt – Cát)',
      chips: ["Cách 20–30 cm", "Đọc 5 lần", "Nghỉ 1.5–2s giữa mỗi lần"],
      svg: `
        <svg viewBox="0 0 150 110" width="145" height="105">
          <circle cx="32" cy="52" r="18" fill="#3b82f6" fill-opacity="0.2" stroke="#60a5fa" stroke-width="2"/>
          <circle cx="28" cy="48" r="2.2" fill="#93c5fd"/><path d="M24 58 Q32 64 40 58" fill="none" stroke="#93c5fd" stroke-width="2" stroke-linecap="round"/>
          <path class="anim-wave" d="M58 40 Q66 52 58 64" fill="none" stroke="#22c55e" stroke-width="2.5" stroke-linecap="round"/>
          <path class="anim-wave-2" d="M68 32 Q80 52 68 72" fill="none" stroke="#22c55e" stroke-width="2.5" stroke-linecap="round"/>
          <rect x="92" y="24" width="32" height="56" rx="6" fill="#334155" stroke="#94a3b8" stroke-width="2"/>
          <rect x="96" y="30" width="24" height="40" rx="2" fill="#0f172a"/>
          <circle cx="108" cy="75" r="2" fill="#94a3b8"/>
          <line x1="50" y1="95" x2="92" y2="95" stroke="#f59e0b" stroke-width="1.8" stroke-dasharray="3 2"/>
          <text x="71" y="106" text-anchor="middle" fill="#fcd34d" font-size="11" font-weight="700">20–30 cm</text>
        </svg>`
    },
    {
      id: "vua",
      short: "2. Vừa",
      label: "hey_vietcast",
      badge: "NHÃN: hey_vietcast (2/4)",
      badgeClass: "",
      title: "Khoảng cách tự nhiên (50 – 80 cm)",
      desc: "Đặt điện thoại trên bàn trước mặt (~50–80 cm). Đọc 5 lần xen kẽ hơi nhanh, hơi chậm, ngữ điệu tự nhiên như đang gọi trợ lý ảo.",
      phrase: 'Đọc 5 lần:  "Hey VietCast"   (ngữ điệu tự nhiên)',
      chips: ["Cách 50–80 cm", "Xen kẽ nhanh / chậm", "Nghỉ 1.5–2s"],
      svg: `
        <svg viewBox="0 0 150 110" width="145" height="105">
          <circle cx="24" cy="52" r="16" fill="#3b82f6" fill-opacity="0.2" stroke="#60a5fa" stroke-width="2"/>
          <path class="anim-wave" d="M48 42 Q55 52 48 62" fill="none" stroke="#38bdf8" stroke-width="2.2" stroke-linecap="round"/>
          <path class="anim-wave-2" d="M62 34 Q72 52 62 70" fill="none" stroke="#38bdf8" stroke-width="2.2" stroke-linecap="round"/>
          <path class="anim-wave-3" d="M77 28 Q90 52 77 76" fill="none" stroke="#38bdf8" stroke-width="2.2" stroke-linecap="round"/>
          <rect x="108" y="28" width="28" height="50" rx="5" fill="#334155" stroke="#94a3b8" stroke-width="2"/>
          <rect x="112" y="34" width="20" height="34" rx="2" fill="#0f172a"/>
          <line x1="40" y1="95" x2="108" y2="95" stroke="#38bdf8" stroke-width="1.8" stroke-dasharray="3 2"/>
          <text x="74" y="106" text-anchor="middle" fill="#7dd3fc" font-size="11" font-weight="700">50–80 cm</text>
        </svg>`
    },
    {
      id: "xa",
      short: "3. Hơi xa",
      label: "hey_vietcast",
      badge: "NHÃN: hey_vietcast (3/4)",
      badgeClass: "",
      title: "Hơi xa mic (1 – 1.5 mét)",
      desc: "Để điện thoại cách 1–1.5 mét. Nói to và rõ hơn một chút 5 lần, nghỉ 1.5–2 giây giữa mỗi lần.",
      phrase: 'Đọc to rõ 5 lần:  "Hey VietCast!"',
      chips: ["Cách 1–1.5 m", "Nói to rõ", "Đọc 5 lần"],
      svg: `
        <svg viewBox="0 0 150 110" width="145" height="105">
          <circle cx="20" cy="52" r="14" fill="#3b82f6" fill-opacity="0.2" stroke="#60a5fa" stroke-width="2"/>
          <path class="anim-wave" d="M42 40 Q50 52 42 64" fill="none" stroke="#a855f7" stroke-width="2.2" stroke-linecap="round"/>
          <path class="anim-wave-2" d="M62 32 Q74 52 62 72" fill="none" stroke="#a855f7" stroke-width="2.2" stroke-linecap="round"/>
          <path class="anim-wave-3" d="M84 24 Q98 52 84 80" fill="none" stroke="#a855f7" stroke-width="2.2" stroke-linecap="round"/>
          <rect x="118" y="34" width="22" height="40" rx="4" fill="#334155" stroke="#94a3b8" stroke-width="2"/>
          <line x1="34" y1="95" x2="118" y2="95" stroke="#c084fc" stroke-width="1.8" stroke-dasharray="3 2"/>
          <text x="76" y="106" text-anchor="middle" fill="#d8b4fe" font-size="11" font-weight="700">1 – 1.5 m</text>
        </svg>`
    },
    {
      id: "nhac",
      short: "4. Có nhạc",
      label: "hey_vietcast",
      badge: "NHÃN: hey_vietcast (4/4)",
      badgeClass: "",
      title: "Đọc khi đang mở nhạc nền nhẹ",
      desc: "Mở sẵn nhạc nhỏ ở máy khác / loa gần đó, rồi đọc \"Hey VietCast\" 5 lần tự nhiên (giúp AI vẫn nghe rõ khi bạn đang hát/livestream).",
      phrase: 'Mở nhạc nhẹ + đọc 5 lần:  "Hey VietCast"',
      chips: ["Có nhạc nền nhỏ", "Đọc 5 lần", "Nghỉ 1.5–2s"],
      svg: `
        <svg viewBox="0 0 150 110" width="145" height="105">
          <circle cx="38" cy="58" r="20" fill="#22c55e" fill-opacity="0.16" stroke="#22c55e" stroke-width="2"/>
          <text x="38" y="65" text-anchor="middle" font-size="22">🎵</text>
          <path class="anim-wave" d="M66 44 Q74 56 66 68" fill="none" stroke="#22c55e" stroke-width="2.4" stroke-linecap="round"/>
          <path class="anim-wave-2" d="M78 36 Q90 56 78 76" fill="none" stroke="#22c55e" stroke-width="2.4" stroke-linecap="round"/>
          <rect x="102" y="26" width="30" height="54" rx="6" fill="#334155" stroke="#94a3b8" stroke-width="2"/>
          <text x="75" y="104" text-anchor="middle" fill="#86efac" font-size="11" font-weight="700">Nhạc nhẹ + Gọi lệnh</text>
        </svg>`
    },
    {
      id: "unknown",
      short: "5. Từ khác",
      label: "unknown",
      badge: "NHÃN: unknown (Chống báo nhầm)",
      badgeClass: "unknown",
      title: "Đọc các từ gần âm & câu nói thường (~25 giây)",
      desc: "Đọc lần lượt các cụm từ gợi ý bên dưới (mỗi cụm nghỉ ~1 giây). Tuyệt đối KHÔNG đọc đủ cụm \"Hey VietCast\"!",
      phrase: "Đọc theo các thẻ bên dưới (chống nhận nhầm khi hát/nói chuyện):",
      chips: [
        "VietCast", "Hey bạn", "Hey ơi", "Việt Nam", "viết tắt",
        "biết cách", "cắt nhạc", "mở nhạc vàng đi", "tăng âm lượng",
        "giảm tiếng vang", "alo một hai ba", "xin chào mọi người"
      ],
      svg: `
        <svg viewBox="0 0 150 110" width="145" height="105">
          <rect x="18" y="18" width="66" height="32" rx="10" fill="#f59e0b" fill-opacity="0.18" stroke="#f59e0b" stroke-width="2"/>
          <text x="51" y="38" text-anchor="middle" fill="#fcd34d" font-size="11" font-weight="700">Việt Nam?</text>
          <rect x="64" y="56" width="68" height="32" rx="10" fill="#ef4444" fill-opacity="0.18" stroke="#ef4444" stroke-width="2"/>
          <text x="98" y="76" text-anchor="middle" fill="#fca5a5" font-size="11" font-weight="700">Viết tắt!</text>
          <text x="75" y="105" text-anchor="middle" fill="#fcd34d" font-size="11" font-weight="700">KHÔNG đọc Hey VietCast</text>
        </svg>`
    },
    {
      id: "noise",
      short: "6. Tiếng ồn",
      label: "noise",
      badge: "NHÃN: noise (Môi trường)",
      badgeClass: "noise",
      title: "Thu tiếng ồn nền (~20 giây)",
      desc: "KHÔNG nói từ khóa. Để mic tự thu tiếng phòng yên tĩnh, tiếng quạt, tiếng gõ phím hoặc tiếng nhạc nền đang phát.",
      phrase: "Im lặng hoặc chỉ mở nhạc nền / gõ phím trong ~20 giây",
      chips: ["Không gọi từ khóa", "Tiếng quạt / phòng", "Nhạc nền / gõ phím"],
      svg: `
        <svg viewBox="0 0 150 110" width="145" height="105">
          <g stroke="#a855f7" stroke-width="3" stroke-linecap="round">
            <line class="anim-wave"   x1="30" y1="45" x2="30" y2="65"/>
            <line class="anim-wave-2" x1="45" y1="30" x2="45" y2="80"/>
            <line class="anim-wave-3" x1="60" y1="40" x2="60" y2="70"/>
            <line class="anim-wave"   x1="75" y1="22" x2="75" y2="88"/>
            <line class="anim-wave-2" x1="90" y1="36" x2="90" y2="74"/>
            <line class="anim-wave-3" x1="105" y1="28" x2="105" y2="82"/>
            <line class="anim-wave"   x1="120" y1="44" x2="120" y2="66"/>
          </g>
          <text x="75" y="105" text-anchor="middle" fill="#d8b4fe" font-size="11" font-weight="700">Tiếng nền / Nhạc</text>
        </svg>`
    }
  ];

  let curStep = 0;
  const doneSteps = new Set(JSON.parse(localStorage.getItem("vc_done") || "[]"));

  // Audio state
  let audioCtx = null, mediaStream = null, processor = null, sourceNode = null;
  let recordedChunks = [], inputSampleRate = 48000;
  let isRecording = false, timerInt = null, recStartMs = 0, lastWavBlob = null, lastDuration = 0;

  // DOM refs
  const elSpeaker = document.getElementById("speaker");
  const elGender = document.getElementById("gender");
  const elRegion = document.getElementById("region");
  const elStepsBar = document.getElementById("steps-bar");
  const elGuideSvg = document.getElementById("guide-svg");
  const elGuideBadge = document.getElementById("guide-badge");
  const elGuideTitle = document.getElementById("guide-title");
  const elGuideDesc = document.getElementById("guide-desc");
  const elGuidePhrase = document.getElementById("guide-phrase");
  const elGuideChips = document.getElementById("guide-chips");
  const elWave = document.getElementById("wave");
  const waveCtx = elWave.getContext("2d");
  const elTimer = document.getElementById("timer");
  const elHint = document.getElementById("rec-hint");
  const btnRec = document.getElementById("btn-rec");
  const btnNext = document.getElementById("btn-next");
  const previewBox = document.getElementById("preview-box");
  const previewAudio = document.getElementById("preview-audio");
  const btnUpload = document.getElementById("btn-upload");
  const btnRetry = document.getElementById("btn-retry");
  const elToast = document.getElementById("toast");

  // Restore speaker info
  elSpeaker.value = localStorage.getItem("vc_speaker") || "";
  elGender.value = localStorage.getItem("vc_gender") || "nam";
  elRegion.value = localStorage.getItem("vc_region") || "bac";
  [elSpeaker, elGender, elRegion].forEach(el => {
    el.addEventListener("change", () => {
      localStorage.setItem("vc_speaker", elSpeaker.value.trim());
      localStorage.setItem("vc_gender", elGender.value);
      localStorage.setItem("vc_region", elRegion.value);
    });
  });

  function showToast(msg, isErr = false) {
    elToast.textContent = msg;
    elToast.className = "toast show" + (isErr ? " err" : "");
    clearTimeout(showToast._t);
    showToast._t = setTimeout(() => elToast.classList.remove("show"), 3200);
  }

  function renderSteps() {
    elStepsBar.innerHTML = "";
    STEPS.forEach((s, idx) => {
      const b = document.createElement("button");
      b.className = "step-pill" + (idx === curStep ? " active" : "") + (doneSteps.has(s.id) ? " done" : "");
      b.textContent = (doneSteps.has(s.id) ? "✓ " : "") + s.short;
      b.onclick = () => { if (!isRecording) { curStep = idx; clearPreview(); renderSteps(); } };
      elStepsBar.appendChild(b);
    });
    const st = STEPS[curStep];
    elGuideSvg.innerHTML = st.svg;
    elGuideBadge.textContent = st.badge;
    elGuideBadge.className = "badge " + st.badgeClass;
    elGuideTitle.textContent = st.title;
    elGuideDesc.textContent = st.desc;
    elGuidePhrase.textContent = st.phrase;
    elGuideChips.innerHTML = st.chips.map(c => `<span class="chip">${c}</span>`).join("");
  }

  function clearWave() {
    waveCtx.fillStyle = "#0f172a";
    waveCtx.fillRect(0, 0, elWave.width, elWave.height);
    waveCtx.strokeStyle = "#334155";
    waveCtx.beginPath();
    waveCtx.moveTo(0, elWave.height / 2);
    waveCtx.lineTo(elWave.width, elWave.height / 2);
    waveCtx.stroke();
  }

  function drawWave(samples) {
    waveCtx.fillStyle = "#0f172a";
    waveCtx.fillRect(0, 0, elWave.width, elWave.height);
    waveCtx.strokeStyle = isRecording ? "#22c55e" : "#3b82f6";
    waveCtx.lineWidth = 2;
    waveCtx.beginPath();
    const step = Math.max(1, Math.floor(samples.length / elWave.width));
    const mid = elWave.height / 2;
    for (let x = 0; x < elWave.width; x++) {
      const v = samples[x * step] || 0;
      const y = mid + v * (mid - 4);
      if (x === 0) waveCtx.moveTo(x, y);
      else waveCtx.lineTo(x, y);
    }
    waveCtx.stroke();
  }

  function clearPreview() {
    lastWavBlob = null;
    lastDuration = 0;
    previewBox.classList.remove("show");
    previewAudio.src = "";
    elTimer.textContent = "00:00";
    elHint.textContent = 'Bấm "Bắt đầu ghi âm", đọc đúng hướng dẫn rồi bấm "Dừng"';
    clearWave();
  }

  function downsampleBuffer(chunks, inRate, outRate) {
    let totalLen = 0;
    for (const c of chunks) totalLen += c.length;
    const merged = new Float32Array(totalLen);
    let offset = 0;
    for (const c of chunks) { merged.set(c, offset); offset += c.length; }

    if (inRate === outRate) return merged;
    const ratio = inRate / outRate;
    const newLen = Math.round(totalLen / ratio);
    const out = new Float32Array(newLen);
    for (let i = 0; i < newLen; i++) {
      const pos = i * ratio;
      const idx = Math.floor(pos);
      const frac = pos - idx;
      const s0 = merged[idx] || 0;
      const s1 = merged[Math.min(idx + 1, totalLen - 1)] || 0;
      out[i] = s0 + (s1 - s0) * frac;
    }
    return out;
  }

  function encodeWav16k(floatSamples) {
    const numSamples = floatSamples.length;
    const buffer = new ArrayBuffer(44 + numSamples * 2);
    const view = new DataView(buffer);
    const writeStr = (off, str) => { for (let i = 0; i < str.length; i++) view.setUint8(off + i, str.charCodeAt(i)); };

    writeStr(0, "RIFF");
    view.setUint32(4, 36 + numSamples * 2, true);
    writeStr(8, "WAVE");
    writeStr(12, "fmt ");
    view.setUint32(16, 16, true);
    view.setUint16(20, 1, true);           // PCM
    view.setUint16(22, 1, true);           // Mono
    view.setUint32(24, TARGET_SR, true);   // 16000 Hz
    view.setUint32(28, TARGET_SR * 2, true);
    view.setUint16(32, 2, true);
    view.setUint16(34, 16, true);          // 16-bit
    writeStr(36, "data");
    view.setUint32(40, numSamples * 2, true);

    let off = 44;
    for (let i = 0; i < numSamples; i++) {
      let s = Math.max(-1, Math.min(1, floatSamples[i]));
      view.setInt16(off, s < 0 ? s * 0x8000 : s * 0x7fff, true);
      off += 2;
    }
    return new Blob([buffer], { type: "audio/wav" });
  }

  async function startRec() {
    if (!navigator.mediaDevices || !navigator.mediaDevices.getUserMedia) {
      showToast("Trình duyệt không hỗ trợ ghi âm (cần mở bằng HTTPS!)", true);
      return;
    }
    try {
      mediaStream = await navigator.mediaDevices.getUserMedia({
        audio: { channelCount: 1, echoCancellation: false, noiseSuppression: false, autoGainControl: false }
      });
      const AudioCtx = window.AudioContext || window.webkitAudioContext;
      audioCtx = new AudioCtx();
      if (audioCtx.state === "suspended") await audioCtx.resume();
      inputSampleRate = audioCtx.sampleRate;

      sourceNode = audioCtx.createMediaStreamSource(mediaStream);
      processor = audioCtx.createScriptProcessor(4096, 1, 1);
      recordedChunks = [];

      processor.onaudioprocess = (e) => {
        if (!isRecording) return;
        const input = e.inputBuffer.getChannelData(0);
        recordedChunks.push(new Float32Array(input));
        drawWave(input);
      };

      sourceNode.connect(processor);
      processor.connect(audioCtx.destination);

      isRecording = true;
      recStartMs = Date.now();
      previewBox.classList.remove("show");
      btnRec.textContent = "⏹️ Dừng ghi âm";
      btnRec.classList.add("recording");
      elHint.textContent = "Đang ghi âm... Đọc rõ ràng, nghỉ 1.5–2s giữa mỗi lần!";

      timerInt = setInterval(() => {
        const sec = Math.floor((Date.now() - recStartMs) / 1000);
        const mm = String(Math.floor(sec / 60)).padStart(2, "0");
        const ss = String(sec % 60).padStart(2, "0");
        elTimer.textContent = `${mm}:${ss}`;
        if (sec >= 90) stopRec();
      }, 200);
    } catch (err) {
      showToast("Không mở được micro: " + err.message, true);
    }
  }

  function stopRec() {
    if (!isRecording) return;
    isRecording = false;
    clearInterval(timerInt);
    btnRec.textContent = "⏺️ Bắt đầu ghi âm";
    btnRec.classList.remove("recording");

    if (processor) { processor.disconnect(); processor = null; }
    if (sourceNode) { sourceNode.disconnect(); sourceNode = null; }
    if (mediaStream) { mediaStream.getTracks().forEach(t => t.stop()); mediaStream = null; }
    if (audioCtx) { audioCtx.close(); audioCtx = null; }

    const pcm16k = downsampleBuffer(recordedChunks, inputSampleRate, TARGET_SR);
    lastDuration = +(pcm16k.length / TARGET_SR).toFixed(2);
    lastWavBlob = encodeWav16k(pcm16k);

    previewAudio.src = URL.createObjectURL(lastWavBlob);
    previewBox.classList.add("show");
    elHint.textContent = `Đã thu ${lastDuration}s (16 kHz Mono, ${(lastWavBlob.size / 1024).toFixed(1)} KB). Nghe thử rồi bấm "Gửi lên Server"!`;
  }

  btnRec.onclick = () => (isRecording ? stopRec() : startRec());
  btnRetry.onclick = () => clearPreview();
  btnNext.onclick = () => {
    if (isRecording) return;
    curStep = (curStep + 1) % STEPS.length;
    clearPreview();
    renderSteps();
  };

  btnUpload.onclick = async () => {
    const speaker = elSpeaker.value.trim();
    if (!speaker) {
      showToast("Vui lòng nhập Tên của bạn ở phía trên trước khi gửi!", true);
      elSpeaker.focus();
      return;
    }
    if (!lastWavBlob) return;

    const st = STEPS[curStep];
    btnUpload.disabled = true;
    btnUpload.textContent = "⏳ Đang gửi...";
    try {
      const qs = new URLSearchParams({
        speaker,
        gender: elGender.value,
        region: elRegion.value,
        label: st.label,
        scenario: st.id,
        duration: String(lastDuration),
      });
      const res = await fetch(`/api/upload?${qs.toString()}`, {
        method: "POST",
        headers: { "Content-Type": "audio/wav" },
        body: lastWavBlob,
      });
      const data = await res.json();
      if (!res.ok || !data.ok) throw new Error(data.error || "Upload failed");

      doneSteps.add(st.id);
      localStorage.setItem("vc_done", JSON.stringify([...doneSteps]));
      showToast(`✓ Đã lưu ${data.filename} (${data.duration_sec}s)!`);
      clearPreview();
      if (curStep < STEPS.length - 1) curStep++;
      renderSteps();
    } catch (e) {
      showToast("Lỗi gửi file: " + e.message, true);
    } finally {
      btnUpload.disabled = false;
      btnUpload.textContent = "☁️ Gửi lên Server";
    }
  };

  // ==================== TABS & ADMIN ====================
  const tabBtns = document.querySelectorAll(".tab-btn");
  const secCollect = document.getElementById("tab-collect");
  const secAdmin = document.getElementById("tab-admin");

  tabBtns.forEach(b => {
    b.onclick = () => {
      tabBtns.forEach(x => x.classList.remove("active"));
      b.classList.add("active");
      const isAdmin = b.dataset.tab === "admin";
      secCollect.classList.toggle("hidden", isAdmin);
      secAdmin.classList.toggle("hidden", !isAdmin);
      if (isAdmin) loadAdmin();
    };
  });

  async function loadAdmin() {
    try {
      const [sRes, rRes] = await Promise.all([fetch("/api/stats"), fetch("/api/recordings")]);
      const st = await sRes.json();
      const rec = await rRes.json();

      document.getElementById("st-total").textContent = st.total_files;
      document.getElementById("st-speakers").textContent = st.unique_speakers;
      document.getElementById("st-wake").textContent = st.counts.hey_vietcast || 0;
      document.getElementById("st-unk").textContent = (st.counts.unknown || 0) + (st.counts.noise || 0);

      const prog = document.getElementById("prog-bars");
      const labels = [
        { k: "hey_vietcast", name: "hey_vietcast (Wake Word)", color: "#3b82f6" },
        { k: "unknown",      name: "unknown (Từ khác)",        color: "#f59e0b" },
        { k: "noise",        name: "noise (Tiếng ồn)",         color: "#a855f7" },
      ];
      prog.innerHTML = labels.map(l => {
        const cnt = st.counts[l.k] || 0;
        const dur = st.durations[l.k] || 0;
        const tgt = st.targets[l.k] || 20;
        const pct = Math.min(100, Math.round((cnt / tgt) * 100));
        return `
          <div class="prog-row">
            <div class="prog-top"><span><b>${l.name}</b></span><span>${cnt} file (${dur}s) / mục tiêu ${tgt} file</span></div>
            <div class="prog-bar"><div class="prog-fill" style="width:${pct}%;background:${l.color};"></div></div>
          </div>`;
      }).join("");

      const list = document.getElementById("rec-list");
      if (!rec.recordings.length) {
        list.innerHTML = '<div style="color:var(--muted);font-size:13px;text-align:center;padding:18px;">Chưa có bản ghi nào.</div>';
        return;
      }
      list.innerHTML = rec.recordings.map(r => `
        <div class="rec-item">
          <div class="rec-item-top">
            <div>
              <span class="badge ${r.label === 'unknown' ? 'unknown' : r.label === 'noise' ? 'noise' : ''}" style="margin:0 6px 0 0;">${r.label}</span>
              <b>${r.speaker_name}</b> <span class="rec-meta">(${r.gender || "-"}, ${r.region || "-"} • ${r.scenario})</span>
            </div>
            <button class="btn btn-ghost btn-sm" onclick="window._delRec(${r.id})">🗑️ Xóa</button>
          </div>
          <div class="rec-meta">${r.filename} • ${r.duration_sec}s • ${(r.file_size / 1024).toFixed(1)} KB • ${r.created_at}</div>
          <audio controls preload="none" src="/api/wav/${r.label}/${encodeURIComponent(r.filename)}"></audio>
        </div>`).join("");
    } catch (e) {
      showToast("Không tải được thống kê: " + e.message, true);
    }
  }

  window._delRec = async (id) => {
    if (!confirm("Xóa bản ghi #" + id + "?")) return;
    await fetch(`/api/recordings/${id}`, { method: "DELETE" });
    showToast("Đã xóa bản ghi #" + id);
    loadAdmin();
  };

  document.getElementById("btn-refresh").onclick = loadAdmin;
  renderSteps();
  clearWave();
})();
