// Deliberately wasteful, to show what the optimizer removes.
module redundant(input a, input b, output y, output z);
    wire unused, t;
    assign unused = a | b;           // dead gate
    assign t = ~~a;                  // double negation
    assign y = (t & b) | (b & a);    // common subexpression
    assign z = a & a;                // idempotence
endmodule
