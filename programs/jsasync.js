import * as os from "os";
print("async: scheduling a timer via os.setTimeout...");
os.setTimeout(function(){ print("async: TIMER CALLBACK FIRED on Amni-Core!"); }, 10);
print("async: script body done, event loop runs next");
