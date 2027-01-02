use std::env;
use std::fs::File;
use std::hint::black_box;
use std::io::{self, Read, Write};
use std::mem::size_of;
use std::time::Instant;

const GUARD: usize = 16;

struct Row<'a> {
    values: &'a [Element],
    out: &'a mut [u8],
}

fn read_word(input: &mut impl Read) -> io::Result<usize> {
    let mut bytes = [0; 4];
    input.read_exact(&mut bytes)?;
    Ok(u32::from_le_bytes(bytes) as usize)
}

fn read_exact_file(mut file: impl Read, bytes: usize) -> io::Result<Vec<u8>> {
    let mut data = vec![0; bytes];
    file.read_exact(&mut data)?;
    if file.read(&mut [0])? != 0 {
        return Err(io::Error::other("expected end of file"));
    }
    Ok(data)
}

fn send_event(events: &mut File, replies: &mut File, event: u8) -> io::Result<()> {
    events.write_all(&[event])?;
    events.flush()?;
    let mut reply = [0];
    replies.read_exact(&mut reply)?;
    if reply[0] != b'G' {
        return Err(io::Error::other("event exchange failed"));
    }
    Ok(())
}

fn main() -> io::Result<()> {
    let args: Vec<_> = env::args().collect();
    if args.len() != 2 {
        return Err(io::Error::other("expected one mode"));
    }
    let mode = args[1].as_str();
    if mode == "clock" {
        let mut output = io::stdout().lock();
        for _ in 0..1024 {
            let start = Instant::now();
            let elapsed = start.elapsed().as_nanos();
            writeln!(output, "{elapsed}")?;
        }
        return output.flush();
    }
    let warm = match mode {
        "sample" | "counters" | "control" => true,
        "verify" | "end-to-end" => false,
        _ => return Err(io::Error::other("unknown mode")),
    };

    let mut input = io::stdin().lock();
    let count = read_word(&mut input)?;
    let width = read_word(&mut input)?;
    if !(1..=256).contains(&count) || !(1..=65536).contains(&width) {
        return Err(io::Error::other("invalid dimensions"));
    }
    let mut lengths = Vec::with_capacity(count);
    for _ in 0..count {
        let length = read_word(&mut input)?;
        if length > width {
            return Err(io::Error::other("invalid row length"));
        }
        lengths.push(length);
    }
    let values: Vec<Element> = read_exact_file(input, count * width * size_of::<Element>())?
        .chunks_exact(size_of::<Element>())
        .map(|bytes| Element::from_le_bytes(bytes.try_into().unwrap()))
        .collect();
    for (row, &length) in values.chunks_exact(width).zip(&lengths) {
        if row[length..].iter().any(|&value| value != 0) {
            return Err(io::Error::other("nonzero padding"));
        }
    }
    let original = values.clone();

    let stride = width + 2 * GUARD;
    let expected = if OUTPUT {
        read_exact_file(File::open("payload.expected")?, count * stride)?
    } else {
        Vec::new()
    };
    let mut payload = vec![0; expected.len()];
    let mut warmup = vec![0; count];
    let mut results = vec![0; count];
    let mut elapsed = None;
    let passes = if warm { 2 } else { 1 };
    for pass in 0..passes {
        payload.fill(0xA5);
        let mut slots = payload.chunks_exact_mut(stride);
        let mut rows = Vec::with_capacity(count);
        for (values, &length) in values.chunks_exact(width).zip(&lengths) {
            let row = Row {
                values: &values[..length],
                out: if OUTPUT {
                    &mut slots.next().unwrap()[GUARD..GUARD + length]
                } else {
                    &mut []
                },
            };
            row.out.fill(0);
            rows.push(row);
        }

        if warm && pass == 0 {
            pli_batch(&mut rows, &mut warmup);
        } else if mode == "sample" {
            let start = Instant::now();
            pli_batch(&mut rows, &mut results);
            let ns = start.elapsed().as_nanos();
            if ns == 0 {
                return Err(io::Error::other("nonpositive elapsed time"));
            }
            elapsed = Some(ns);
        } else if mode == "counters" || mode == "control" {
            let mut events = File::create("events")?;
            let mut replies = File::open("replies")?;
            send_event(&mut events, &mut replies, b'R')?;
            if mode != "control" {
                pli_batch(&mut rows, &mut results);
            }
            send_event(&mut events, &mut replies, b'D')?;
            if mode == "control" {
                break;
            }
        } else {
            pli_batch(&mut rows, &mut results);
        }

        if black_box(values.as_slice()) != original {
            return Err(io::Error::other("batch modified input"));
        }
        if payload != expected {
            return Err(io::Error::other("output differs from payload.expected"));
        }
    }
    if warm && mode != "control" && warmup != results {
        return Err(io::Error::other("warmup results differ"));
    }

    let answers = if mode == "control" { warmup } else { results };
    let mut output = io::stdout().lock();
    for result in answers {
        writeln!(output, "{result}")?;
    }
    output.flush()?;
    if let Some(ns) = elapsed {
        writeln!(io::stderr(), "{ns}")?;
    }
    Ok(())
}
