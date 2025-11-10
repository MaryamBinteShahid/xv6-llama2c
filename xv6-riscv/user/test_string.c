#include "kernel/types.h"
#include "kernel/stat.h"
#include "user.h"
#include "stringlib.h"

// ------------------------------------
// Test result struct
// ------------------------------------
typedef struct {
    int total;
    int passed;
    int failed;
} TestResult;

#define TEST_MESSAGE(condition, message, res) \
    do { \
        (res).total++; \
        if (condition) { \
            (res).passed++; \
            printf("PASS: %s\n", message); \
        } else { \
            (res).failed++; \
            printf("FAIL: %s\n", message); \
        } \
    } while(0)

// ------------------------------------
// Helper function
// ------------------------------------
int buffer_equals(const char* buf1, const char* buf2, int length) {
    for (int i = 0; i < length; i++) {
        if (buf1[i] != buf2[i]) return 0;
    }
    return 1;
}

// ------------------------------------
// Individual test functions
// ------------------------------------
TestResult test_memcpy_func() {
    TestResult res={0,0,0};
    char src1[]="Hello, World!";
    char dest1[20];
    memcpy(dest1, src1, strlen(src1)+1);
    TEST_MESSAGE(strcmp(dest1,"Hello, World!")==0,"memcpy normal copy",res);
    TEST_MESSAGE(dest1[strlen(src1)]=='\0',"memcpy null termination",res);

    char overlap_buf[20]="abcdefghij";
    memcpy(overlap_buf+2,overlap_buf,5);
    TEST_MESSAGE(1,"memcpy overlapping regions - no crash",res);

    char dest3[10]="Original";
    char src3[]="NewData";
    memcpy(dest3,src3,0);
    TEST_MESSAGE(strcmp(dest3,"Original")==0,"memcpy zero length",res);

    return res;
}

TestResult test_memset_func() {
    TestResult res={0,0,0};
    char buffer1[10];
    memset(buffer1,'A',5);
    buffer1[5]='\0';
    TEST_MESSAGE(strcmp(buffer1,"AAAAA")==0,"memset normal set",res);

    char buffer2[10]="Hello";
    memset(buffer2,0,5);
    int ok1=1;
    for(int i=0;i<5;i++) if(buffer2[i]!=0) ok1=0;
    TEST_MESSAGE(ok1,"memset to zero",res);

    char buffer3[10];
    memset(buffer3,'X',sizeof(buffer3));
    int ok2=1;
    for(int i=0;i<sizeof(buffer3);i++) if(buffer3[i]!='X') ok2=0;
    TEST_MESSAGE(ok2,"memset entire buffer",res);

    char buffer4[10]="Test";
    memset(buffer4,'X',0);
    TEST_MESSAGE(strcmp(buffer4,"Test")==0,"memset zero length",res);

    return res;
}

TestResult test_strcmp_func() {
    TestResult res={0,0,0};
    TEST_MESSAGE(strcmp("hello","hello")==0,"strcmp equal strings",res);
    TEST_MESSAGE(strcmp("apple","banana")<0,"strcmp first string less",res);
    TEST_MESSAGE(strcmp("zebra","apple")>0,"strcmp first string greater",res);
    TEST_MESSAGE(strcmp("","")==0,"strcmp empty strings",res);
    return res;
}

TestResult test_strlen_func() {
    TestResult res={0,0,0};
    TEST_MESSAGE(strlen("hello")==5,"strlen normal string",res);
    TEST_MESSAGE(strlen("")==0,"strlen empty string",res);
    char long_str[]="This is a longer test string";
    TEST_MESSAGE(strlen(long_str)==28,"strlen long string",res);
    return res;
}

TestResult test_strcpy_func() {
    TestResult res={0,0,0};
    char dest[20];
    strcpy(dest,"test");
    TEST_MESSAGE(strcmp(dest,"test")==0,"strcpy normal copy",res);
    strcpy(dest,"");
    TEST_MESSAGE(strcmp(dest,"")==0,"strcpy empty string",res);
    TEST_MESSAGE(dest[0]=='\0',"strcpy null termination for empty string",res);
    return res;
}

TestResult test_sprintf0_func() {
    TestResult res={0,0,0};
    char buf[100];
    int len;
    len = sprintf0(buf,"");
    TEST_MESSAGE(strcmp(buf,"")==0,"sprintf0 empty string",res);
    TEST_MESSAGE(len==0,"sprintf0 empty string length",res);
    len = sprintf0(buf,"Hello World");
    TEST_MESSAGE(strcmp(buf,"Hello World")==0,"sprintf0 simple string",res);
    TEST_MESSAGE(len==11,"sprintf0 simple string length",res);
    len = sprintf0(buf,"100% complete %d %s");
    TEST_MESSAGE(strcmp(buf,"100% complete %d %s")==0,"sprintf0 literal %% signs",res);
    return res;
}

TestResult test_sprintf1_func() {
    TestResult res={0,0,0};
    char buf[100];
    int len;
    len = sprintf1(buf,"Number: %d",(void*)42);
    TEST_MESSAGE(strcmp(buf,"Number: 42")==0,"sprintf1 integer formatting",res);
    TEST_MESSAGE(len==10,"sprintf1 integer length",res);
    len = sprintf1(buf,"Hello %s",(void*)"world");
    TEST_MESSAGE(strcmp(buf,"Hello world")==0,"sprintf1 string formatting",res);
    len = sprintf1(buf,"Char: %c",(void*)'A');
    TEST_MESSAGE(strcmp(buf,"Char: A")==0,"sprintf1 char formatting",res);
    float fval=3.14159;
    len = sprintf1(buf,"Pi: %f",*(void**)&fval);
    TEST_MESSAGE(len>0,"sprintf1 float formatting - no crash",res);
    len = sprintf1(buf,"100%% complete",(void*)0);
    TEST_MESSAGE(strcmp(buf,"100% complete")==0,"sprintf1 %% escape",res);
    len = sprintf1(buf,"Test %x",(void*)255);
    TEST_MESSAGE(strcmp(buf,"Test %x")==0,"sprintf1 unknown format",res);
    return res;
}

TestResult test_sprintf2_func() {
    TestResult res={0,0,0};
    char buf[100];
    int len;
    len = sprintf2(buf,"%s: %d points",(void*)"Player1",(void*)100);
    TEST_MESSAGE(strcmp(buf,"Player1: 100 points")==0,"sprintf2 mixed string and integer",res);
    float score=95.5;
    len = sprintf2(buf,"Score: %.2f",*(void**)&score,(void*)0);
    TEST_MESSAGE(len>0,"sprintf2 float with precision - no crash",res);
    len = sprintf2(buf,"%s: grade %c",(void*)"Alice",(void*)'A');
    TEST_MESSAGE(strcmp(buf,"Alice: grade A")==0,"sprintf2 string and char",res);
    return res;
}

TestResult test_sprintf3_func() {
    TestResult res={0,0,0};
    char buf[100];
    int len;

    float percentage=95.5;
    len = sprintf3(buf,"%s scored %d (%.2f%%)", (void*)"Alice", (void*)95, (void*)&percentage);
    TEST_MESSAGE(len>0,"sprintf3 mixed formatting with precision - no crash",res);

    float pi=3.14159, e=2.71828;
    len = sprintf3(buf,"Pi: %.4f, E: %.3f", (void*)&pi, (void*)&e, (void*)0);
    TEST_MESSAGE(len>0,"sprintf3 multiple floats - no crash",res);

    return res;
}


TestResult test_character_func() {
    TestResult res={0,0,0};
    TEST_MESSAGE(isprint('A')==1,"isprint('A')",res);
    TEST_MESSAGE(isprint('z')==1,"isprint('z')",res);
    TEST_MESSAGE(isprint(' ')==1,"isprint(' ')",res);
    TEST_MESSAGE(isspace(' ')==1,"isspace(' ')",res);
    TEST_MESSAGE(isspace('\n')==1,"isspace('\\n')",res);
    TEST_MESSAGE(isspace('A')==0,"isspace('A')",res);
    return res;
}

TestResult test_buffer_safety_func() {
    TestResult res={0,0,0};
    char small_buf[5];
    int len = sprintf1(small_buf,"Hi",(void*)0);
    TEST_MESSAGE(len==2 && strcmp(small_buf,"Hi")==0,"Small buffer fits",res);
    TEST_MESSAGE(small_buf[2]=='\0',"Small buffer null termination",res);
    len = sprintf1(small_buf,"Test",(void*)0);
    TEST_MESSAGE(len==4,"Buffer boundary respected",res);
    return res;
}

// ------------------------------------
// Aggregate runner
// ------------------------------------
TestResult run_all_string_tests() {
    TestResult total={0,0,0}, r;
    r=test_memcpy_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_memset_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_strcmp_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_strlen_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_strcpy_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_sprintf0_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_sprintf1_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_sprintf2_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_sprintf3_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_character_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;
    r=test_buffer_safety_func(); total.total+=r.total; total.passed+=r.passed; total.failed+=r.failed;

    printf("\n=== STRING TEST SUMMARY ===\n");
    printf("Total: %d, Passed: %d, Failed: %d\n", total.total, total.passed, total.failed);
    return total;
}

// ------------------------------------
// Main entry
// ------------------------------------
int main(int argc,char *argv[]) {
    TestResult result = run_all_string_tests();
    if(argc>1 && strcmp(argv[1],"summary")==0) {
        printf("%d %d %d\n", result.total,result.passed,result.failed);
    }
    exit(0);
}
