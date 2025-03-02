
/// Function that handles the code execution with the commands. [Not entirely finished]
pub fn execute(command: String) -> Result<(), Box<dyn std::error::Error>> {
    let cmd = command.split_whitespace();

    let args = cmd.into_iter().collect::<Vec<&str>>();
    let cmd = args[0];
    let args = &args[1..];

    match cmd {
        "install" => {
            println!("Installing...");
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
            return Err("\x1b[1m\x1b[31mFatal. \x1b[39mCommand not found [help for the list of commands]".into());
        }
    }

    return Ok(())
}