int a;
#pragma mark with text
int b;
#pragma mark
int c;
#pragma mark - it's "unterminated
int d;
#pragma mark /* not a comment
int e;
# pragma /* c */ mark // d
int f;
#pragma mark one \
two \
three
int line = __LINE__;
int g _Pragma("mark x") h;
#pragma pack(1)
int i;
