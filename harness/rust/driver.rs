//! The driver of ONE leaf of the port: « driver [cases [answers]] » reads a file of cases (/cases/cases) and
//! writes a file of answers (/answers/answers), one answer per case (the judge's framing, the same as the
//! reference's driver). It is the project's own, never a candidate's, and it holds no `unsafe` either.
//!
//! It gives each call a buffer zeroed anew and a copy of the case of exactly its length, and ends the process at
//! once when a leaf panics (the build says `-C panic=abort`).
use std::fs;
use std::process::exit;

fn main() {
    let args: Vec<String> = std::env::args().collect();
    let cases_path = args.get(1).map(String::as_str).unwrap_or("/cases/cases");
    let answers_path = args.get(2).map(String::as_str).unwrap_or("/answers/answers");
    let cases = match fs::read(cases_path) {
        Ok(bytes) => bytes,
        Err(_) => exit(3),
    };
    let mut answers: Vec<u8> = Vec::new();
    let (mut at, mut index) = (0usize, 0u32);
    while at + 4 <= cases.len() {
        let length = u32::from_le_bytes([cases[at], cases[at + 1], cases[at + 2], cases[at + 3]]) as usize;
        at += 4;
        if length > cases.len() - at {
            exit(3);
        }
        let given: Vec<u8> = cases[at..at + length].to_vec(); // the case in a block of its own, of exactly its length
        let room = 12 * length + 64;
        let mut out = vec![0u8; room]; // zeroed anew: nothing of one call reaches the next through it
        let answer = port::ANSWER(&given, &mut out);
        answers.extend_from_slice(&index.to_le_bytes());
        match answer {
            Ok(count) if count <= room => {
                answers.push(0);
                answers.extend_from_slice(&(count as u32).to_le_bytes());
                answers.extend_from_slice(&out[..count]);
            }
            Ok(_) => exit(4),
            Err(()) => {
                answers.push(1);
                answers.extend_from_slice(&0u32.to_le_bytes());
            }
        }
        index += 1;
        at += length;
    }
    if at != cases.len() || fs::write(answers_path, &answers).is_err() {
        exit(3);
    }
}
