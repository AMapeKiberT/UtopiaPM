use crate::ubuild::{self,Ubuild};


/// Function that handles the code execution with the commands. [Not entirely finished]
pub fn execute(command: String) -> Result<(), Box<dyn std::error::Error>> {
    let cmd = command.split_whitespace();

    let args = cmd.into_iter().collect::<Vec<&str>>();
    let cmd = args[0];
    let args = &args[1..];

    match cmd {
        "install" => {
            if args[0] == "-u" {
                let package = args[1];
                let separator = if package.contains("\\") { "\\" } else { "/" };
                let pkg_name = package.split(separator).last().unwrap();
                eprintln!("\x1b[1mParsing {pkg_name}...\x1b[22m");
                let ubuild: Ubuild = ubuild::parse_ubuild(package).unwrap_or_else(|e| {
                    eprintln!("{}", e);
                    std::process::exit(1);
                });
                let _ = ubuild::install(ubuild);
            }
        },
        "remove" => {
            println!("Removing...");
        },
        "clean" => {
            println!("Cleaning...");
        },
        "help" => {
            println!("Help...");
        },
        _ => {
            return Err("\x1b[1m\x1b[31mFatal. \x1b[39mCommand not found [help for the list of commands]\x1b[22m".into());
        }
    }

    return Ok(())
}