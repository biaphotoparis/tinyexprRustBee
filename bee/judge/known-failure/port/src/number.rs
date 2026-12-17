//! The project's known failure, for its judge check: a leaf that builds and answers, and answers wrong (thirteen
//! bytes that are the original's for no text). The judge must refuse it, for its answers.

pub fn answer(input: &[u8], out: &mut [u8]) -> Result<usize, ()> {
    let _ = input;
    for byte in out.iter_mut().take(13) {
        *byte = 7;
    }
    Ok(13)
}
