use execution::execute;

mod ubuild;
mod cmds;
mod execution;

fn main() {
    let cmd = cmds::main();
    match cmd {
        Ok(cmd) => {
            execute(cmd);
        },
        Err(e) => {
            println!("{}", e);
        }
    }
}
