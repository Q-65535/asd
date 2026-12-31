// First, run "gcc main.c -o asd" to compile this compiler.
// Then run "asd example.asd" to compile this expamle source code.


// The declaration syntax is:

// Declare a variable:
global_variable: i32 = 8;
// Declare a constant:
global_constant: i32 : 5;

// Function is the first class member in this language.
// You declare a function just like you declare a variable.
// Here, "(i32, i32) -> void" is the type of this function
// which means the function takes two 32-bit integer values
// as input parameters and returns void.
global_func: (i32, i32) -> void : (z: i32, x: i32) -> void {
    local_variable: i32 = 123;
    if global_constant {
        global_variable = 5;
        local_variable = 321;
    }

    // Declare a local function.
    local_func: (i32) -> void : (param_1: i32) -> void {
        local_variable: i32 = 999;
        if local_variable {
            local_variable = 888;
        }
    }
}

// It seems very verbose to write so many stuff to declare a function...
// But this is for consistency consideration. we will
// add automatic type reference in the future; at that time
// that function can be written as: global_func :: (z: i32, x: i32) -> void {..} in
// which type infomation is ommited.
