use std::env;
use std::path::{Path, PathBuf};
use tinyasr::{lid, Files, Models, Transcription, DEFAULT_BEAM};

fn models_dir() -> PathBuf {
    env::args()
        .nth(1)
        .map(PathBuf::from)
        .unwrap_or_else(|| PathBuf::from("models"))
}

fn load_pack(dir: &Path, pack: &str) -> Result<Models, String> {
    let asr = std::fs::read(dir.join(format!("{pack}.tzf"))).map_err(|e| e.to_string())?;
    let vad = std::fs::read(dir.join("silero_vad.onnx")).map_err(|e| e.to_string())?;
    let mut models = Models::load(Files {
        asr: &asr,
        vad: &vad,
    })
    .map_err(|e| e.to_string())?;
    let para = std::fs::read(dir.join("tinypar.tpar")).map_err(|e| e.to_string())?;
    models.set_para(Some(&para)).map_err(|e| e.to_string())?;
    models.set_threads(4);
    Ok(models)
}

fn transcribe_silence(models: &Models, lang: &str) -> Result<String, String> {
    let pcm = vec![0.0f32; 16_000];
    let mut file = Transcription::new(models, lang, DEFAULT_BEAM)?;
    file.push(&pcm);
    file.finish();
    let mut words = Vec::new();
    for piece in file {
        words.extend(piece);
    }
    Ok(words
        .into_iter()
        .map(|w| w.text)
        .collect::<Vec<_>>()
        .join(" "))
}

fn read_wav_f32(path: &Path) -> Result<Vec<f32>, String> {
    let bytes = std::fs::read(path).map_err(|e| e.to_string())?;
    if bytes.len() < 44 || &bytes[0..4] != b"RIFF" || &bytes[8..12] != b"WAVE" {
        return Err("not a WAV file".into());
    }
    let mut pos = 12usize;
    let mut data = None;
    let mut sr = 0u32;
    let mut ch = 0u16;
    let mut bits = 0u16;
    while pos + 8 <= bytes.len() {
        let id = &bytes[pos..pos + 4];
        let sz = u32::from_le_bytes(bytes[pos + 4..pos + 8].try_into().unwrap()) as usize;
        let start = pos + 8;
        let end = start.saturating_add(sz).min(bytes.len());
        if id == b"fmt " && sz >= 16 {
            ch = u16::from_le_bytes(bytes[start + 2..start + 4].try_into().unwrap());
            sr = u32::from_le_bytes(bytes[start + 4..start + 8].try_into().unwrap());
            bits = u16::from_le_bytes(bytes[start + 14..start + 16].try_into().unwrap());
        } else if id == b"data" {
            data = Some(&bytes[start..end]);
        }
        pos = end + (sz % 2);
    }
    let data = data.ok_or("WAV has no data chunk")?;
    if ch != 1 || sr != 16_000 || bits != 16 {
        return Err(format!("need 16 kHz mono 16-bit WAV, got {ch} ch {sr} Hz {bits} bit"));
    }
    let mut pcm = Vec::with_capacity(data.len() / 2);
    for c in data.chunks_exact(2) {
        let v = i16::from_le_bytes([c[0], c[1]]);
        pcm.push(v as f32 / 32768.0);
    }
    Ok(pcm)
}

fn transcribe_wav(models: &Models, lang: &str, path: &Path) -> Result<String, String> {
    let pcm = read_wav_f32(path)?;
    let mut file = Transcription::new(models, lang, DEFAULT_BEAM)?;
    file.push(&pcm);
    file.finish();
    let mut words = Vec::new();
    for piece in file {
        words.extend(piece);
    }
    Ok(words
        .into_iter()
        .map(|w| w.text)
        .collect::<Vec<_>>()
        .join(" "))
}

fn lid_wav(dir: &Path, wav: &Path, allow: &[String]) {
    let vad = std::fs::read(dir.join("silero_vad.onnx")).expect("read vad");
    let mut detector = lid::Model::from_file(dir.join("tinylid.bin")).expect("load tinylid");
    detector.set_vad(&vad).expect("tinylid vad");
    detector.set_threads(4);
    let pcm = read_wav_f32(wav).expect("wav");
    let cands: Vec<&str> = allow.iter().map(String::as_str).collect();
    match detector.detect(&pcm, &cands) {
        Some((lang, p)) => println!("{lang} {p}"),
        None => println!(""),
    }
}

fn main() {
    let args: Vec<String> = env::args().collect();
    if args.get(1).map(String::as_str) == Some("lid") {
        let wav = PathBuf::from(args.get(2).expect("wav"));
        let dir = args.get(3).map(PathBuf::from).unwrap_or_else(|| PathBuf::from("models"));
        let allow: Vec<String> = args.get(4).map(|s| s.split(',').map(|c| c.to_string()).collect()).unwrap_or_default();
        lid_wav(&dir, &wav, &allow);
        return;
    }
    if args.get(1).map(String::as_str) == Some("para") {
        let path = PathBuf::from(args.get(2).expect("text"));
        let lang = args.get(3).map(String::as_str).unwrap_or("en");
        let dir = args.get(4).map(PathBuf::from).unwrap_or_else(|| PathBuf::from("models"));
        let para = std::fs::read(dir.join("tinypar.tpar")).expect("tinypar");
        let text = std::fs::read_to_string(&path).expect("text");
        if args.get(5).map(String::as_str) == Some("--probs") {
            let sents: Vec<&str> = text.lines().map(str::trim).filter(|s| !s.is_empty()).collect();
            let probs = tinyasr::para_probs(&para, lang, &sents).expect("para");
            for p in probs {
                println!("{} {} {}", p[0], p[1], p[2]);
            }
            return;
        }
        println!("{}", tinyasr::para_format_text(&para, lang, &text).expect("para"));
        return;
    }
    if args.get(1).map(String::as_str) == Some("transcribe") {
        let pack = args.get(2).expect("pack");
        let wav = PathBuf::from(args.get(3).expect("wav"));
        let lang = args.get(4).expect("lang");
        let dir = args.get(5).map(PathBuf::from).unwrap_or_else(|| PathBuf::from("models"));
        let models = load_pack(&dir, pack).expect("load pack");
        let beam = args.get(6).and_then(|s| s.parse().ok()).unwrap_or(tinyasr::DEFAULT_BEAM);
        let pcm = read_wav_f32(&wav).expect("wav");
        let mut file = tinyasr::Transcription::new(&models, lang, beam).expect("session");
        file.push(&pcm);
        file.finish();
        let mut words = Vec::new();
        for piece in file {
            words.extend(piece);
        }
        let text = words.into_iter().map(|w| w.text).collect::<Vec<_>>().join(" ");
        println!("{text}");
        return;
    }
    let dir = models_dir();
    let english = load_pack(&dir, "en-ru-uk").expect("load English pack");
    println!("en-ru-uk langs: {}", english.langs().join(", "));
    let silent_en = transcribe_silence(&english, "en").expect("english silence pass");
    println!("en silence transcript: {silent_en:?}");

    let hindi = load_pack(&dir, "hi-mr-ur").expect("load Hindi pack");
    println!("hi-mr-ur langs: {}", hindi.langs().join(", "));
    let silent_hi = transcribe_silence(&hindi, "hi").expect("hindi silence pass");
    println!("hi silence transcript: {silent_hi:?}");

    let vad = std::fs::read(dir.join("silero_vad.onnx")).expect("read vad");
    let mut detector = lid::Model::from_file(dir.join("tinylid.bin")).expect("load tinylid");
    detector.set_vad(&vad).expect("tinylid vad");
    println!("tinylid loaded");
}
