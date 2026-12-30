console.log("ok " + (process.argv.length - 2));
function f() {
    throw new Error("oops");
}
f();
