#include <stddef.h>
#include "kernel/types.h"
#include "user/user.h"
#include "user/xv6_math.h"
#include "user/udp_client.h"
#include "user/stringlib.h"
#include "user/xv6_stdlib.h"

#define NUM_THREADS 3

int bench_mutex;

// Forward declarations
static void xputs(int fd, const char *s);
static char* itoa_simple(int value, char *buf, int bufsize);


typedef signed char int8_t;
typedef unsigned long long uint64_t;


uint64_t rdtime();




// Global benchmark counters
typedef struct {
    uint64_t matmul_cycles;
    uint64_t activation_cycles;
    uint64_t attention_cycles;
    uint64_t ffn_cycles;
    uint64_t sampling_cycles;
    uint64_t total_inference_cycles;
    
    uint64_t ttft_start;
    uint64_t ttft_end;
    uint64_t generation_start;
    uint64_t generation_end;
    uint64_t program_start;
    uint64_t program_end;
    
    int first_token_generated;
    int total_output_tokens;
} BenchmarkCounters;

// Global instance
static BenchmarkCounters g_bench;

// Initialize counters
static void bench_init(void) {
    memset(&g_bench, 0, sizeof(BenchmarkCounters));
    g_bench.program_start = gettime();
}

// Print final benchmark report
static void bench_print_report(void) {
    uint64_t ttft = g_bench.ttft_end - g_bench.ttft_start;
    uint64_t end_to_end = g_bench.program_end - g_bench.program_start;
    
    // Calculate TPS
    double generation_time_sec = 0.0;
    double tps = 0.0;
    if (g_bench.generation_end > g_bench.generation_start && g_bench.total_output_tokens > 1) {
        uint64_t gen_cycles = g_bench.generation_end - g_bench.generation_start;
        generation_time_sec = (double)gen_cycles / 1000000000.0; // assuming nanoseconds
        tps = (double)(g_bench.total_output_tokens - 1) / generation_time_sec;
    }
    
    // Calculate hotspot percentages
    uint64_t total_inf = g_bench.total_inference_cycles;
    double matmul_pct = total_inf > 0 ? (100.0 * g_bench.matmul_cycles) / total_inf : 0.0;
    double activation_pct = total_inf > 0 ? (100.0 * g_bench.activation_cycles) / total_inf : 0.0;
    double attention_pct = total_inf > 0 ? (100.0 * g_bench.attention_cycles) / total_inf : 0.0;
    double ffn_pct = total_inf > 0 ? (100.0 * g_bench.ffn_cycles) / total_inf : 0.0;
    double sampling_pct = total_inf > 0 ? (100.0 * g_bench.sampling_cycles) / total_inf : 0.0;
    
    xputs(1, "\n\n========================================\n");
    xputs(1, "PRIMARY METRICS:\n");
    xputs(1, "========================================\n");
    
    // TTFT
    xputs(1, "TTFT: ");
    char buf[64];
    // Print as uint64_t - simple approach for large numbers
    // We'll print it in parts if needed
    uint64_t ttft_val = ttft;
    itoa_simple((int)(ttft_val / 1000000), buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, "M + ");
    itoa_simple((int)(ttft_val % 1000000), buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, " ticks/ns\n");
    
    // TPS
    xputs(1, "TPS: ");
    // Format TPS with 2 decimals
    int tps_whole = (int)tps;
    int tps_frac = (int)((tps - tps_whole) * 100);
    itoa_simple(tps_whole, buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, ".");
    if (tps_frac < 10) xputs(1, "0");
    itoa_simple(tps_frac, buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, " tokens/sec\n");
    
    // End-to-End
    xputs(1, "End-to-End: ");
    uint64_t e2e_val = end_to_end;
    itoa_simple((int)(e2e_val / 1000000), buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, "M + ");
    itoa_simple((int)(e2e_val % 1000000), buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, " ticks/ns\n");
    
    xputs(1, "\n========================================\n");
    xputs(1, "HOTSPOT BREAKDOWN (% of inference time):\n");
    xputs(1, "========================================\n");
    
    // matmul
    xputs(1, "matmul(): ");
    itoa_simple((int)matmul_pct, buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, ".");
    itoa_simple((int)((matmul_pct - (int)matmul_pct) * 10), buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, "%\n");
    
    // Activations
    xputs(1, "Activations (expf, sqrtf): ");
    itoa_simple((int)activation_pct, buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, ".");
    itoa_simple((int)((activation_pct - (int)activation_pct) * 10), buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, "%\n");
    
    // Attention
    xputs(1, "Attention: ");
    itoa_simple((int)attention_pct, buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, ".");
    itoa_simple((int)((attention_pct - (int)attention_pct) * 10), buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, "%\n");
    
    // FFN
    xputs(1, "FFN: ");
    itoa_simple((int)ffn_pct, buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, ".");
    itoa_simple((int)((ffn_pct - (int)ffn_pct) * 10), buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, "%\n");
    
    // Sampling
    xputs(1, "Sampling: ");
    itoa_simple((int)sampling_pct, buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, ".");
    itoa_simple((int)((sampling_pct - (int)sampling_pct) * 10), buf, sizeof(buf));
    xputs(1, buf);
    xputs(1, "%\n");
    
    xputs(1, "========================================\n\n");
}



// -------------------------
// xv6-friendly strcat
// -------------------------
char *xv6_strcat(char *dest, const char *src) {
char *d = dest;
while (*d) d++;
while (*src) *d++ = *src++;
*d = '\0';
return dest;
}
#define strcat xv6_strcat

// ---------- small xv6-friendly utilities ----------

// write NUL-terminated string to fd
static void xputs(int fd, const char *s) {
    if (!s) return;
    int len = 0;
    while (s[len]) ++len;
    write(fd, s, len);
}

// simple integer->string for small ints
static char* itoa_simple(int value, char *buf, int bufsize) {
    if (bufsize <= 0) return buf;
    int pos = 0;
    unsigned int v = (value < 0) ? -value : value;
    if (v == 0) {
        if (pos < bufsize - 1) buf[pos++] = '0';
        buf[pos] = '\0';
        return buf;
    }
    char tmp[32];
    int tp = 0;
    while (v && tp < (int)sizeof(tmp)) {
        tmp[tp++] = '0' + (v % 10);
        v /= 10;
    }
    if (value < 0) {
        if (pos < bufsize - 1) buf[pos++] = '-';
    }
    for (int i = tp - 1; i >= 0; --i) {
        if (pos < bufsize - 1) buf[pos++] = tmp[i];
    }
    buf[pos] = '\0';
    return buf;
}

// tiny formatter for tokens/sec (two decimals)
static void xprintf_toksec(int fd, double v) {
    char buf[80];
    long scaled = (long)(v * 100.0 + 0.5);
    int whole = (int)(scaled / 100);
    int frac = (int)(scaled % 100);
    char whole_s[32];
    itoa_simple(whole, whole_s, sizeof(whole_s));
    int pos = 0;
    int i = 0;
    while (whole_s[i] && pos < (int)sizeof(buf)-1) buf[pos++] = whole_s[i++];
    if (pos < (int)sizeof(buf)-1) buf[pos++] = '.';
    if (pos < (int)sizeof(buf)-1) buf[pos++] = '0' + ((frac / 10) % 10);
    if (pos < (int)sizeof(buf)-1) buf[pos++] = '0' + (frac % 10);
    if (pos < (int)sizeof(buf)-1) buf[pos++] = '\n';
    buf[pos] = '\0';
    write(fd, buf, pos);
}

// parse "<0xHH>" style token into a byte; returns 1 on success
static int parse_hex_byte(const char *s, unsigned char *out) {
    if (!s) return 0;
    if (s[0] != '<') return 0;
    if (s[1] != '0' || (s[2] != 'x' && s[2] != 'X')) return 0;
    char a = s[3];
    char b = s[4];
    if (!a || !b) return 0;
    int hi = -1, lo = -1;
    if (a >= '0' && a <= '9') hi = a - '0';
    else if (a >= 'a' && a <= 'f') hi = a - 'a' + 10;
    else if (a >= 'A' && a <= 'F') hi = a - 'A' + 10;
    if (b >= '0' && b <= '9') lo = b - '0';
    else if (b >= 'a' && b <= 'f') lo = b - 'a' + 10;
    else if (b >= 'A' && b <= 'F') lo = b - 'A' + 10;
    if (hi < 0 || lo < 0) return 0;
    *out = (unsigned char)((hi << 4) | lo);
    return 1;
}

// printable or whitespace test (avoid <ctype.h>)
static int is_printable_or_space(unsigned char c) {
    if (c >= 32 && c <= 126) return 1; // printable ASCII
    if (c == 9 || c == 10 || c == 13 || c == 32) return 1; // tab, nl, cr, space
    return 0;
}

// ---------- Models / Data structures ----------

typedef struct {
    int dim;
    int hidden_dim;
    int n_layers;
    int n_heads;
    int n_kv_heads;
    int vocab_size;
    int seq_len;
} Config;

typedef struct {
    float* token_embedding_table;
    float* rms_att_weight;
    float* rms_ffn_weight;
    float* wq;
    float* wk;
    float* wv;
    float* wo;
    float* w1;
    float* w2;
    float* w3;
    float* rms_final_weight;
    float* wcls;
} TransformerWeights;

typedef struct {
    float *x, *xb, *xb2;
    float *hb, *hb2;
    float *q, *k, *v;
    float *att;
    float *logits;
    float *key_cache;
    float *value_cache;
} RunState;

typedef struct {
    Config config;
    TransformerWeights weights;
    RunState state;
    int fd;
    float* data;
    int file_size;
} Transformer;

// ---------- runstate allocation ----------

// In malloc_run_state function, replace all calloc calls:
void malloc_run_state(RunState* s, Config* p) {
    int kv_dim = (p->dim * p->n_kv_heads) / p->n_heads;
    
    // Replace calloc with malloc + memset for zero initialization
    s->x = malloc(p->dim * sizeof(float));
    memset(s->x, 0, p->dim * sizeof(float));
    
    s->xb = malloc(p->dim * sizeof(float));
    memset(s->xb, 0, p->dim * sizeof(float));
    
    s->xb2 = malloc(p->dim * sizeof(float));
    memset(s->xb2, 0, p->dim * sizeof(float));
    
    s->hb = malloc(p->hidden_dim * sizeof(float));
    memset(s->hb, 0, p->hidden_dim * sizeof(float));
    
    s->hb2 = malloc(p->hidden_dim * sizeof(float));
    memset(s->hb2, 0, p->hidden_dim * sizeof(float));
    
    s->q = malloc(p->dim * sizeof(float));
    memset(s->q, 0, p->dim * sizeof(float));
    
    int key_cache_size = p->n_layers * p->seq_len * kv_dim;
    s->key_cache = malloc(key_cache_size * sizeof(float));
    memset(s->key_cache, 0, key_cache_size * sizeof(float));
    
    s->value_cache = malloc(key_cache_size * sizeof(float));
    memset(s->value_cache, 0, key_cache_size * sizeof(float));
    
    s->att = malloc(p->n_heads * p->seq_len * sizeof(float));
    memset(s->att, 0, p->n_heads * p->seq_len * sizeof(float));
    
    s->logits = malloc(p->vocab_size * sizeof(float));
    memset(s->logits, 0, p->vocab_size * sizeof(float));
    
    if (!s->x || !s->xb || !s->xb2 || !s->hb || !s->hb2 || !s->q
     || !s->key_cache || !s->value_cache || !s->att || !s->logits) {
        xputs(2, "malloc failed!\n");
        exit(1);
    }
}

void free_run_state(RunState* s) {
    free(s->x); free(s->xb); free(s->xb2);
    free(s->hb); free(s->hb2);
    free(s->q); free(s->att); free(s->logits);
    free(s->key_cache); free(s->value_cache);
}

// ---------- memory mapping helper (maps into network buffer pointer) ----------

void memory_map_weights(TransformerWeights *w, Config* p, float* ptr, int shared_weights) {
    int head_size = p->dim / p->n_heads;
    unsigned long long n_layers = p->n_layers;
    w->token_embedding_table = ptr;
    ptr += (unsigned long long)p->vocab_size * p->dim;
    w->rms_att_weight = ptr;
    ptr += n_layers * p->dim;
    w->wq = ptr;
    ptr += n_layers * p->dim * (p->n_heads * head_size);
    w->wk = ptr;
    ptr += n_layers * p->dim * (p->n_kv_heads * head_size);
    w->wv = ptr;
    ptr += n_layers * p->dim * (p->n_kv_heads * head_size);
    w->wo = ptr;
    ptr += n_layers * (p->n_heads * head_size) * p->dim;
    w->rms_ffn_weight = ptr;
    ptr += n_layers * p->dim;
    w->w1 = ptr;
    ptr += n_layers * p->dim * p->hidden_dim;
    w->w2 = ptr;
    ptr += n_layers * p->hidden_dim * p->dim;
    w->w3 = ptr;
    ptr += n_layers * p->dim * p->hidden_dim;
    w->rms_final_weight = ptr;
    ptr += p->dim;
    // skip freq cis (if present)
    ptr += p->seq_len * head_size / 2;
    ptr += p->seq_len * head_size / 2;
    w->wcls = shared_weights ? w->token_embedding_table : ptr;
}

// ---------- read checkpoint via UDP client ----------
// Assumes fetch_model_weights(uint*) returns malloc'ed char* buffer and sets size
void read_checkpoint(Config* config, TransformerWeights* weights, float** data, int* file_size) {
    uint u_size = 0;
    char *raw = fetch_model_weights(&u_size);
    if (!raw || u_size == 0) {
        xputs(2, "fetch_model_weights failed!\n");
        exit(1);
    }
    // copy config from buffer
    memcpy(config, raw, sizeof(Config));
    int shared_weights = config->vocab_size > 0 ? 1 : 0;
    config->vocab_size = config->vocab_size < 0 ? -config->vocab_size : config->vocab_size;
    float* weights_ptr = (float*)(raw + sizeof(Config));
    memory_map_weights(weights, config, weights_ptr, shared_weights);
    *data = (float*)raw;
    *file_size = (int)u_size;
}

void build_transformer(Transformer *t, char* checkpoint_path) {
    t->fd = -1;
    t->data = NULL;
    t->file_size = 0;
    read_checkpoint(&t->config, &t->weights, &t->data, &t->file_size);
    malloc_run_state(&t->state, &t->config);
}

void free_transformer(Transformer* t) {
    if (t->data != NULL) {
        free(t->data);
        t->data = NULL;
    }
    t->file_size = 0;
    t->fd = -1;
    free_run_state(&t->state);
}

// ---------- neural net primitives ----------


// RMSNorm with both loops parallelized using 2 threads
typedef struct {
    float* x;
    float* o;
    float* weight;
    int start;
    int end;
    float partial_sum;
    float ss;  // For normalization phase
    int phase; // 1 = compute sum, 2 = normalize
} RMSThreadData;

void rmsnorm_worker(void* arg) {
    RMSThreadData* data = (RMSThreadData*)arg;
    
    if (data->phase == 1) {
        // Phase 1: Compute partial sum of squares
        data->partial_sum = 0.0f;
        for (int j = data->start; j < data->end; j++) {
            data->partial_sum += data->x[j] * data->x[j];
        }
    } else if (data->phase == 2) {
        // Phase 2: Normalize
        for (int j = data->start; j < data->end; j++) {
            data->o[j] = data->weight[j] * (data->ss * data->x[j]);
        }
    }
    
    thread_exit();
}

void rmsnorm(float* o, float* x, float* weight, int size) {
    uint64_t start = gettime();
    
    if (size < 1024) {  // High threshold for xv6
        // Serial version for small sizes
        float ss = 0.0f;
        for (int j = 0; j < size; j++) ss += x[j] * x[j];
        ss /= size;
        ss += 1e-5f;
        ss = 1.0f / xv6_sqrtf(ss);
        for (int j = 0; j < size; j++) o[j] = weight[j] * (ss * x[j]);
    } else {
        // 2-thread parallel version
        RMSThreadData data[2];
        int threads[2];
        
        int half = size / 2;
        
        // ----- PHASE 1: Parallel sum of squares -----
        // Thread 0: first half
        data[0].x = x;
        data[0].start = 0;
        data[0].end = half;
        data[0].phase = 1;
        
        // Thread 1: second half
        data[1].x = x;
        data[1].start = half;
        data[1].end = size;
        data[1].phase = 1;
        
        // Launch threads for phase 1
        threads[0] = thread_create(rmsnorm_worker, &data[0]);
        threads[1] = thread_create(rmsnorm_worker, &data[1]);
        
        // Wait for both threads
        thread_join(threads[0]);
        thread_join(threads[1]);
        
        // Combine partial sums and compute scale factor
        float ss = data[0].partial_sum + data[1].partial_sum;
        ss /= size;
        ss += 1e-5f;
        ss = 1.0f / xv6_sqrtf(ss);
        
        // ----- PHASE 2: Parallel normalization -----
        // Reuse same thread data structures
        data[0].o = o;
        data[0].weight = weight;
        data[0].ss = ss;
        data[0].phase = 2;
        // start/end remain the same
        
        data[1].o = o;
        data[1].weight = weight;
        data[1].ss = ss;
        data[1].phase = 2;
        // start/end remain the same
        
        // Launch threads for phase 2
        threads[0] = thread_create(rmsnorm_worker, &data[0]);
        threads[1] = thread_create(rmsnorm_worker, &data[1]);
        
        // Wait for normalization to complete
        thread_join(threads[0]);
        thread_join(threads[1]);
    }
    
    uint64_t end = gettime();
    
    g_bench.activation_cycles += (end - start);
}




// Thread data structure for parallel softmax
typedef struct {
    float* x;
    int start_idx;
    int end_idx;
    float max_val;      // Input: global max value
    float local_max;    // Output: local max found
    float local_sum;    // Output: local sum of exps
    int phase;          // 1 = find max, 2 = compute exp/sum, 3 = normalize
    float sum;          // Input: global sum for normalization
} SoftmaxThreadData;

// Worker function that handles all phases
void softmax_worker(void* arg) {
    SoftmaxThreadData* data = (SoftmaxThreadData*)arg;
    
    if (data->phase == 1) {
        // Phase 1: Find local maximum
        data->local_max = data->x[data->start_idx];
        for (int i = data->start_idx + 1; i < data->end_idx; i++) {
            if (data->x[i] > data->local_max) {
                data->local_max = data->x[i];
            }
        }
    } 
    else if (data->phase == 2) {
        // Phase 2: Compute exp(x - max) and local sum
        data->local_sum = 0.0f;
        for (int i = data->start_idx; i < data->end_idx; i++) {
            data->x[i] = xv6_expf(data->x[i] - data->max_val);
            data->local_sum += data->x[i];
        }
    } 
    else if (data->phase == 3) {
        // Phase 3: Normalize by global sum
        for (int i = data->start_idx; i < data->end_idx; i++) {
            data->x[i] /= data->sum;
        }
    }
    
    thread_exit();
}

// Parallel softmax function with 2 threads
void softmax(float* x, int size) {
    uint64_t start = gettime();
    
    // For small arrays, use serial version (threading overhead not worth it)
    if (size < 1000) {
        float max_val = x[0];
        for (int i = 1; i < size; i++) {
            if (x[i] > max_val) max_val = x[i];
        }
        float sum = 0.0f;
        for (int i = 0; i < size; i++) {
            x[i] = xv6_expf(x[i] - max_val);
            sum += x[i];
        }
        for (int i = 0; i < size; i++) {
            x[i] /= sum;
        }
    } else {
        // Parallel version for large arrays (size >= 1000)
        #define NUM_SOFTMAX_THREADS 2
        
        SoftmaxThreadData data[NUM_SOFTMAX_THREADS];
        int threads[NUM_SOFTMAX_THREADS];
        
        // Split work between 2 threads
        int items_per_thread = size / NUM_SOFTMAX_THREADS;
        int remaining_items = size % NUM_SOFTMAX_THREADS;
        
        // ---------- PHASE 1: Find maximum ----------
        int current_idx = 0;
        for (int t = 0; t < NUM_SOFTMAX_THREADS; t++) {
            data[t].x = x;
            data[t].start_idx = current_idx;
            data[t].end_idx = current_idx + items_per_thread + (t < remaining_items ? 1 : 0);
            data[t].phase = 1;
            
            threads[t] = thread_create(softmax_worker, (void*)&data[t]);
            current_idx = data[t].end_idx;
        }
        
        // Wait for threads and find global maximum
        float max_val = x[0];
        for (int t = 0; t < NUM_SOFTMAX_THREADS; t++) {
            thread_join(threads[t]);
            
          
            if (data[t].local_max > max_val) {
                max_val = data[t].local_max;
            }
        }
        
        // ---------- PHASE 2: Compute exp and sum ----------
        current_idx = 0;
        for (int t = 0; t < NUM_SOFTMAX_THREADS; t++) {
            data[t].start_idx = current_idx;
            data[t].end_idx = current_idx + items_per_thread + (t < remaining_items ? 1 : 0);
            data[t].max_val = max_val;  // Pass global max to all threads
            data[t].phase = 2;
            data[t].local_sum = 0.0f;
            
            threads[t] = thread_create(softmax_worker, (void*)&data[t]);
            current_idx = data[t].end_idx;
        }
        
        // Wait for threads and compute global sum
        float sum = 0.0f;
        for (int t = 0; t < NUM_SOFTMAX_THREADS; t++) {
            thread_join(threads[t]);
            
            
            sum += data[t].local_sum;
        }
        
        // ---------- PHASE 3: Normalize ----------
        current_idx = 0;
        for (int t = 0; t < NUM_SOFTMAX_THREADS; t++) {
            data[t].start_idx = current_idx;
            data[t].end_idx = current_idx + items_per_thread + (t < remaining_items ? 1 : 0);
            data[t].sum = sum;  // Pass global sum to all threads
            data[t].phase = 3;
            
            threads[t] = thread_create(softmax_worker, (void*)&data[t]);
            current_idx = data[t].end_idx;
        }
        
        // Wait for normalization to complete
        for (int t = 0; t < NUM_SOFTMAX_THREADS; t++) {
            thread_join(threads[t]);
        }
    }
    
    uint64_t end = gettime();
    
   mutex_lock(&bench_mutex);
  g_bench.activation_cycles += (end - start);
  mutex_unlock(&bench_mutex);
}

// Parallelized matmul() function
// Thread data structure for matmul
typedef struct {
    float* xout;
    float* x;
    float* w;
    int n;
    int d;
    int start_row;
    int end_row;
} MatmulThreadData;

// Worker function for matmul threads
void matmul_worker(void* arg) {
    MatmulThreadData* data = (MatmulThreadData*)arg;
    
    for (int i = data->start_row; i < data->end_row; i++) {
        float val = 0.0f;
        for (int j = 0; j < data->n; j++) {
            val += data->w[i * data->n + j] * data->x[j];
        }
        data->xout[i] = val;
    }
    
    thread_exit();
}

// Parallelized matmul
void matmul(float* xout, float* x, float* w, int n, int d) {
    uint64_t start = gettime();
    
    int threads[NUM_THREADS];
    MatmulThreadData thread_data[NUM_THREADS];
    
    // Calculate rows per thread
    int rows_per_thread = d / NUM_THREADS;
    int remaining_rows = d % NUM_THREADS;
    
    // Create threads
    int current_row = 0;
    for (int t = 0; t < NUM_THREADS; t++) {
        thread_data[t].xout = xout;
        thread_data[t].x = x;
        thread_data[t].w = w;
        thread_data[t].n = n;
        thread_data[t].d = d;
        thread_data[t].start_row = current_row;
        thread_data[t].end_row = current_row + rows_per_thread + (t < remaining_rows ? 1 : 0);
        
        threads[t] = thread_create(matmul_worker, (void*)&thread_data[t]);
        
        current_row = thread_data[t].end_row;
    }
    
    // Wait for all threads to complete
    for (int t = 0; t < NUM_THREADS; t++) {
        thread_join(threads[t]);
    }
    
    uint64_t end = gettime();
    g_bench.matmul_cycles += (end - start);
}




// Thread data structure for attention
typedef struct {
    int head_start;
    int head_end;
    int n_heads;
    int head_size;
    int pos;
    int seq_len;
    int kv_mul;
    float* q;
    float* att;
    float* xb;
    float* key_cache;
    float* value_cache;
    int loff;
} AttentionThreadData;

// Worker function for attention threads (calls parallel softmax)
void attention_worker(void* arg) {
    AttentionThreadData* data = (AttentionThreadData*)arg;
    
    for (int h = data->head_start; h < data->head_end; h++) {
        float* q = data->q + h * data->head_size;
        float* att = data->att + h * data->seq_len;
        
        // Calculate attention scores for this head
        for (int t = 0; t <= data->pos; t++) {
            float* k = data->key_cache + data->loff + t * (data->head_size * data->n_heads / data->kv_mul) + 
                       (h / data->kv_mul) * data->head_size;
            float score = 0.0f;
            for (int i = 0; i < data->head_size; i++) {
                score += q[i] * k[i];
            }
            score /= xv6_sqrtf(data->head_size);
            att[t] = score;
        }
        
        // Apply softmax on attention scores (this now uses parallel softmax internally)
        softmax(att, data->pos + 1);
        
        // Weighted sum of values
        float* xb = data->xb + h * data->head_size;
        memset(xb, 0, data->head_size * sizeof(float));
        for (int t = 0; t <= data->pos; t++) {
            float* v = data->value_cache + data->loff + t * (data->head_size * data->n_heads / data->kv_mul) + 
                       (h / data->kv_mul) * data->head_size;
            float a = att[t];
            for (int i = 0; i < data->head_size; i++) {
                xb[i] += a * v[i];
            }
        }
    }
    
    thread_exit();
}

// Thread data structure for SwiGLU
typedef struct {
    float* hb;
    float* hb2;
    int start_idx;
    int end_idx;
} SwiGLUThreadData;

// Worker function for SwiGLU threads
void swiglu_worker(void* arg) {
    SwiGLUThreadData* data = (SwiGLUThreadData*)arg;
    
    for (int i = data->start_idx; i < data->end_idx; i++) {
        float val = data->hb[i];
        val *= (1.0f / (1.0f + xv6_expf(-val)));
        val *= data->hb2[i];
        data->hb[i] = val;
    }
    
    thread_exit();
}

// ---------- forward pass ----------

// Instrumented forward pass
float* forward(Transformer* transformer, int token, int pos) {
    uint64_t forward_start = gettime();
    
    Config* p = &transformer->config;
    TransformerWeights* w = &transformer->weights;
    RunState* s = &transformer->state;
    float *x = s->x;
    int dim = p->dim;
    int kv_dim = (p->dim * p->n_kv_heads) / p->n_heads;
    int kv_mul = p->n_heads / p->n_kv_heads;
    int hidden_dim = p->hidden_dim;
    int head_size = dim / p->n_heads;

    float* content_row = w->token_embedding_table + token * dim;
    memcpy(x, content_row, dim * sizeof(*x));

    for (unsigned long long l = 0; l < p->n_layers; l++) {
        rmsnorm(s->xb, x, w->rms_att_weight + l*dim, dim);
        int loff = l * p->seq_len * kv_dim;
        s->k = s->key_cache + loff + pos * kv_dim;
        s->v = s->value_cache + loff + pos * kv_dim;
        matmul(s->q, s->xb, w->wq + l*dim*dim, dim, dim);
        matmul(s->k, s->xb, w->wk + l*dim*kv_dim, dim, kv_dim);
        matmul(s->v, s->xb, w->wv + l*dim*kv_dim, dim, kv_dim);

        // RoPE (track activation time)
        uint64_t rope_start = gettime();
        for (int i = 0; i < dim; i += 2) {
            int head_dim = i % head_size;
            float freq = 1.0f / xv6_powf(10000.0f, head_dim / (float)head_size);
            float val = pos * freq;
            float fcr = xv6_cosf(val);
            float fci = xv6_sinf(val);
            int rotn = i < kv_dim ? 2 : 1;
            for (int v = 0; v < rotn; v++) {
                float* vec = v == 0 ? s->q : s->k;
                float v0 = vec[i];
                float v1 = vec[i+1];
                vec[i]   = v0 * fcr - v1 * fci;
                vec[i+1] = v0 * fci + v1 * fcr;
            }
        }
        uint64_t rope_end = gettime();
        g_bench.activation_cycles += (rope_end - rope_start);

        // MILESTONE 5 TARGET: multihead attention
        // #pragma omp parallel for private(h)

        // Parallelized multihead attention
               // Parallelized multihead attention with parallel softmax
        #define NUM_ATTN_THREADS NUM_THREADS
        int attn_threads[NUM_ATTN_THREADS];
        AttentionThreadData attn_data[NUM_ATTN_THREADS];
        
        uint64_t attn_start = gettime();
        
        int heads_per_thread = p->n_heads / NUM_ATTN_THREADS;
        int remaining_heads = p->n_heads % NUM_ATTN_THREADS;
        
        int current_head = 0;
        for (int t = 0; t < NUM_ATTN_THREADS; t++) {
            attn_data[t].head_start = current_head;
            attn_data[t].head_end = current_head + heads_per_thread + (t < remaining_heads ? 1 : 0);
            attn_data[t].n_heads = p->n_heads;
            attn_data[t].head_size = head_size;
            attn_data[t].pos = pos;
            attn_data[t].seq_len = p->seq_len;
            attn_data[t].kv_mul = kv_mul;
            attn_data[t].q = s->q;
            attn_data[t].att = s->att;
            attn_data[t].xb = s->xb;
            attn_data[t].key_cache = s->key_cache;
            attn_data[t].value_cache = s->value_cache;
            attn_data[t].loff = loff;
            
            attn_threads[t] = thread_create(attention_worker, (void*)&attn_data[t]);
            current_head = attn_data[t].head_end;
        }
        
        // Wait for all attention threads
        for (int t = 0; t < NUM_ATTN_THREADS; t++) {
            thread_join(attn_threads[t]);
        }
        
        uint64_t attn_end = gettime();
        g_bench.attention_cycles += (attn_end - attn_start);

        // Continue with output projection (this line should already exist)
        matmul(s->xb2, s->xb, w->wo + l*dim*dim, dim, dim);
        for (int i = 0; i < dim; i++) x[i] += s->xb2[i];

        // FFN
        uint64_t ffn_start = gettime();
        rmsnorm(s->xb, x, w->rms_ffn_weight + l*dim, dim);
        matmul(s->hb, s->xb, w->w1 + l*dim*hidden_dim, dim, hidden_dim);
        matmul(s->hb2, s->xb, w->w3 + l*dim*hidden_dim, dim, hidden_dim);

        // SwiGLU activation
	  // Parallelized SwiGLU activation
        #define NUM_SWIGLU_THREADS 2
// Parallelized SwiGLU activation
        if (hidden_dim >= 512) {  // Only parallelize for large dimensions
            int swiglu_threads[NUM_SWIGLU_THREADS];
            SwiGLUThreadData swiglu_data[NUM_SWIGLU_THREADS];
            
            uint64_t swiglu_start = gettime();
            
            int items_per_thread = hidden_dim / NUM_SWIGLU_THREADS;
            int remaining_items = hidden_dim % NUM_SWIGLU_THREADS;
            
            int current_idx = 0;
            for (int t = 0; t < NUM_SWIGLU_THREADS; t++) {
                swiglu_data[t].hb = s->hb;
                swiglu_data[t].hb2 = s->hb2;
                swiglu_data[t].start_idx = current_idx;
                swiglu_data[t].end_idx = current_idx + items_per_thread + (t < remaining_items ? 1 : 0);
                
                swiglu_threads[t] = thread_create(swiglu_worker, (void*)&swiglu_data[t]);
                if (swiglu_threads[t] < 0) {
                    xputs(2, "swiglu thread creation failed\n");
                    exit(1);
                }
                
                current_idx = swiglu_data[t].end_idx;
            }
            
            for (int t = 0; t < NUM_SWIGLU_THREADS; t++) {
                thread_join(swiglu_threads[t]);
            }
            
            uint64_t swiglu_end = gettime();
            g_bench.activation_cycles += (swiglu_end - swiglu_start);
        } else {
            // Serial version for small hidden_dim
            uint64_t swiglu_start = gettime();
            for (int i = 0; i < hidden_dim; i++) {
                float val = s->hb[i];
                val *= (1.0f / (1.0f + xv6_expf(-val)));
                val *= s->hb2[i];
                s->hb[i] = val;
            }
            uint64_t swiglu_end = gettime();
            g_bench.activation_cycles += (swiglu_end - swiglu_start);
        }
       
        matmul(s->xb, s->hb, w->w2 + l*dim*hidden_dim, hidden_dim, dim);
        uint64_t ffn_end = gettime();
        g_bench.ffn_cycles += (ffn_end - ffn_start);
        
        for (int i = 0; i < dim; i++) x[i] += s->xb[i];
    }

    rmsnorm(x, x, w->rms_final_weight, dim);
    matmul(s->logits, x, w->wcls, p->dim, p->vocab_size);
    
    uint64_t forward_end = gettime();
    g_bench.total_inference_cycles += (forward_end - forward_start);
    
    return s->logits;
}
// ---------- Tokenizer (in-memory parsed) ----------

typedef struct {
    char *str;
    int id;
} TokenIndex;

typedef struct {
    char** vocab;
    float* vocab_scores;
    TokenIndex *sorted_vocab;
    int vocab_size;
    unsigned int max_token_length;
    unsigned char byte_pieces[512];
} Tokenizer;

int compare_tokens(const void *a, const void *b) {
    return strcmp(((TokenIndex*)a)->str, ((TokenIndex*)b)->str);
}

// build_tokenizer uses fetch_tokenizer(uint*) which returns malloc'ed buffer
void build_tokenizer(Tokenizer* t, int vocab_size) {
    uint tok_size = 0;
    char* buf = fetch_tokenizer(&tok_size);
    if (!buf || tok_size == 0) {
        xputs(2, "Failed to fetch tokenizer\n");
        exit(1);
    }
    t->vocab_size = vocab_size;
    t->vocab = (char**)malloc(vocab_size * sizeof(char*));
    t->vocab_scores = (float*)malloc(vocab_size * sizeof(float));
    t->sorted_vocab = NULL;
    for (int i = 0; i < 256; i++) {
        t->byte_pieces[i * 2] = (unsigned char)i;
        t->byte_pieces[i * 2 + 1] = '\0';
    }
    unsigned char* p = (unsigned char*)buf;
    t->max_token_length = *(int*)p; p += sizeof(int);
    for (int i = 0; i < vocab_size; i++) {
        t->vocab_scores[i] = *(float*)p; p += sizeof(float);
        int len = *(int*)p; p += sizeof(int);
        t->vocab[i] = (char*)malloc(len + 1);
        memcpy(t->vocab[i], p, len);
        t->vocab[i][len] = '\0';
        p += len;
    }
    free(buf);
}

void free_tokenizer(Tokenizer* t) {
    for (int i = 0; i < t->vocab_size; i++) free(t->vocab[i]);
    free(t->vocab);
    free(t->vocab_scores);
    free(t->sorted_vocab);
}

char* decode(Tokenizer* t, int prev_token, int token) {
    char *piece = t->vocab[token];
    if (prev_token == 1 && piece[0] == ' ') piece++;
    unsigned char byte_val;
    if (parse_hex_byte(piece, &byte_val)) {
        piece = (char*)t->byte_pieces + byte_val * 2;
    }
    return piece;
}

void safe_printf(const char *piece) {
    if (!piece) return;
    if (piece[0] == '\0') return;
    if (piece[1] == '\0') {
        unsigned char b = piece[0];
        if (!is_printable_or_space(b)) return;
    }
    int len = 0;
    while (piece[len]) ++len;
    write(1, piece, len);
}

int str_lookup(char *str, TokenIndex *sorted_vocab, int vocab_size) {
    TokenIndex tok = { .str = str };
    TokenIndex *res = bsearch(&tok, sorted_vocab, vocab_size, sizeof(TokenIndex), compare_tokens);
    return res != NULL ? res->id : -1;
}

void encode(Tokenizer* t, char *text, int8_t bos, int8_t eos, int *tokens, int *n_tokens) {
    if (text == NULL) { xputs(2, "cannot encode NULL text\n"); exit(1); }
    if (t->sorted_vocab == NULL) {
        t->sorted_vocab = malloc(t->vocab_size * sizeof(TokenIndex));
        for (int i = 0; i < t->vocab_size; i++) {
            t->sorted_vocab[i].str = t->vocab[i];
            t->sorted_vocab[i].id = i;
        }
        qsort(t->sorted_vocab, t->vocab_size, sizeof(TokenIndex), compare_tokens);
    }
    char* str_buffer = malloc((t->max_token_length*2 +1 +2) * sizeof(char));
    size_t str_len = 0;
    *n_tokens = 0;
    if (bos) tokens[(*n_tokens)++] = 1;
  // printf("DEBUG encode: after bos, n_tokens=%d\n", *n_tokens);

    if (text[0] != '\0') {
        int dummy_prefix = str_lookup(" ", t->sorted_vocab, t->vocab_size);
        tokens[(*n_tokens)++] = dummy_prefix;
    }
 // printf( "DEBUG encode: after dummy prefix, n_tokens=%d\n", *n_tokens);
    for (char *c = text; *c != '\0'; c++) {
        if (((*c) & 0xC0) != 0x80) str_len = 0;
        str_buffer[str_len++] = *c;
        str_buffer[str_len] = '\0';
        if ((*(c+1) & 0xC0) == 0x80 && str_len < 4) continue;
        int id = str_lookup(str_buffer, t->sorted_vocab, t->vocab_size);
        if (id != -1) tokens[(*n_tokens)++] = id;
        else {
//	     printf( "failed lookup for  '%s' \n", str_buffer);
            for (int i=0; i < str_len; i++) tokens[(*n_tokens)++] = (unsigned char)str_buffer[i] + 3;
        }
        str_len = 0;
    }

//printf("DEBUG encode: before merge loop, n_tokens=%d\n", *n_tokens);
    while (1) {
        float best_score = -1e10;
        int best_id = -1;
        int best_idx = -1;
        for (int i=0; i < (*n_tokens-1); i++) {
            str_buffer[0] = '\0';
            strcpy(str_buffer, t->vocab[tokens[i]]);
            strcat(str_buffer, t->vocab[tokens[i+1]]);
            int id = str_lookup(str_buffer, t->sorted_vocab, t->vocab_size);
            if (id != -1 && t->vocab_scores[id] > best_score) {
                best_score = t->vocab_scores[id];
                best_id = id;
                best_idx = i;
            }
        }
        if (best_idx == -1) break;
        tokens[best_idx] = best_id;
        for (int i = best_idx+1; i < (*n_tokens-1); i++) tokens[i] = tokens[i+1];
        (*n_tokens)--;
    }
//printf("DEBUG encode: after merge loop, n_tokens=%d\n", *n_tokens);
    if (eos) tokens[(*n_tokens)++] = 2;
    free(str_buffer);
//printf("DEBUG encode: final n_tokens=%d\n", *n_tokens);
}

// ---------- Sampler ----------

typedef struct {
    float prob;
    int index;
} ProbIndex;

typedef struct {
    int vocab_size;
    ProbIndex* probindex;
    float temperature;
    float topp;
    unsigned long long rng_state;
} Sampler;

int sample_argmax(float* probabilities, int n) {
    int max_i = 0;
    float max_p = probabilities[0];
    for (int i = 1; i < n; i++) if (probabilities[i] > max_p) { max_i = i; max_p = probabilities[i]; }
    return max_i;
}

unsigned int random_u32(unsigned long long *state) {
    *state ^= *state >> 12;
    *state ^= *state << 25;
    *state ^= *state >> 27;
    return (*state * 0x2545F4914F6CDD1Dull) >> 32;
}

float random_f32(unsigned long long *state) {
    return (random_u32(state) >> 8) / 16777216.0f;
}

int sample_mult(float* probabilities, int n, float coin) {
    float cdf = 0.0f;
    for (int i = 0; i < n; i++) {
        cdf += probabilities[i];
        if (coin < cdf) return i;
    }
    return n - 1;
}

int compare_prob(const void* a, const void* b) {
    ProbIndex* A = (ProbIndex*)a; ProbIndex* B = (ProbIndex*)b;
    if (A->prob > B->prob) return -1;
    if (A->prob < B->prob) return 1;
    return 0;
}

int sample_topp(float* probabilities, int n, float topp, ProbIndex* probindex, float coin) {
    int n0 = 0;
    const float cutoff = (1.0f - topp) / (n - 1);
    for (int i = 0; i < n; i++) {
        if (probabilities[i] >= cutoff) {
            probindex[n0].index = i;
            probindex[n0].prob = probabilities[i];
            n0++;
        }
    }
    qsort(probindex, n0, sizeof(ProbIndex), compare_prob);
    float cumulative_prob = 0.0f;
    int last_idx = n0 - 1;
    for (int i = 0; i < n0; i++) {
        cumulative_prob += probindex[i].prob;
        if (cumulative_prob > topp) { last_idx = i; break; }
    }
    float r = coin * cumulative_prob;
    float cdf = 0.0f;
    for (int i = 0; i <= last_idx; i++) {
        cdf += probindex[i].prob;
        if (r < cdf) return probindex[i].index;
    }
    return probindex[last_idx].index;
}

void build_sampler(Sampler* sampler, int vocab_size, float temperature, float topp, unsigned long long rng_seed) {
    sampler->vocab_size = vocab_size;
    sampler->temperature = temperature;
    sampler->topp = topp;
    sampler->rng_state = rng_seed;
    sampler->probindex = malloc(sampler->vocab_size * sizeof(ProbIndex));
}

void free_sampler(Sampler* sampler) { free(sampler->probindex); }

int sample(Sampler* sampler, float* logits) {
    uint64_t sample_start = gettime();
    
    int next;
    if (sampler->temperature == 0.0f) next = sample_argmax(logits, sampler->vocab_size);
    else {
        for (int q=0; q<sampler->vocab_size; q++) logits[q] /= sampler->temperature;
        softmax(logits, sampler->vocab_size);
        float coin = random_f32(&sampler->rng_state);
        if (sampler->topp <= 0 || sampler->topp >= 1) next = sample_mult(logits, sampler->vocab_size, coin);
        else next = sample_topp(logits, sampler->vocab_size, sampler->topp, sampler->probindex, coin);
    }
    
    uint64_t sample_end = gettime();
    g_bench.sampling_cycles += (sample_end - sample_start);
    
    return next;
}

// ---------- timing ----------
// using rdtime() as implemented in your xv6 (returns ticks; here assumed nanoseconds)
long time_in_ms() {
    uint64_t ticks = gettime();
    uint64_t ticks_per_sec = 1000000000; // if rdtime returns nanoseconds
    return (ticks * 1000) / ticks_per_sec;
}

// ---------- generation (minimal) ----------
void generate(Transformer *transformer, Tokenizer *tokenizer, Sampler *sampler, char *prompt, int steps) {
    char *empty_prompt = "";
    if (prompt == NULL) prompt = empty_prompt;
    int num_prompt_tokens = 0;
    int max_prompt_tokens = (int)strlen(prompt) +3;
    int* prompt_tokens = (int*)malloc((max_prompt_tokens + 10) * sizeof(int));
    encode(tokenizer, prompt, 1, 0, prompt_tokens, &num_prompt_tokens);
    if (num_prompt_tokens < 1) { xputs(2, "encoding failed\n"); exit(1); }

    long start = 0;
    int next;
    int token = prompt_tokens[0];
    int pos = 0;
    
    // Mark TTFT start
    g_bench.ttft_start = gettime();

    while (pos < steps) {
        float* logits = forward(transformer, token, pos);
        if (pos < num_prompt_tokens - 1) next = prompt_tokens[pos + 1];
        else {
            next = sample(sampler, logits);
            
            // Track first generated token for TTFT
            if (!g_bench.first_token_generated) {
                g_bench.ttft_end = gettime();
                g_bench.generation_start = gettime();
                g_bench.first_token_generated = 1;
            }
            g_bench.total_output_tokens++;
        }
        pos++;
        if (next == 1) break;
        char* piece = decode(tokenizer, token, next);
        safe_printf(piece);
        token = next;
        if (start == 0) start = time_in_ms();
    }
    
    g_bench.generation_end = gettime();
    
    xputs(1, "\n");
    if (pos > 1) {
        long end = time_in_ms();
        double elapsed_sec = (end - start) / 1000.0;
        double tok_per_sec = (pos - 1) / (elapsed_sec > 0 ? elapsed_sec : 1.0);
        xprintf_toksec(1, tok_per_sec);
    }
    free(prompt_tokens);
}

int main(int argc, char *argv[]) {
    // Initialize benchmarking
    bench_init();

// Initialize mutex for benchmark counters (because multiple softmax can run in parallel)
    mutex_init(&bench_mutex);
    
    char *checkpoint_path = "model.bin";
    int steps = 50;
    float temperature = 0.0f;
    float topp = 1.0f;

    char prompt_buf[700];
    char *prompt = prompt_buf;
    strcpy(prompt, "Once upon a time");

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-t") == 0 && i + 1 < argc) {
            temperature = atof(argv[++i]);
        } else if (strcmp(argv[i], "-p") == 0 && i + 1 < argc) {
            topp = atof(argv[++i]);
        } else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) {
            steps = atoi(argv[++i]);
        } else if (strcmp(argv[i], "-i") == 0) {
            prompt[0] = '\0';
            i++;
            while (i < argc && argv[i][0] != '-') {
                if (strlen(prompt) + strlen(argv[i]) + 2 > sizeof(prompt_buf)) {
                    printf("Prompt too long!\n");
                    exit(1);
                }
                strcat(prompt, argv[i]);
                if (i + 1 < argc && argv[i + 1][0] != '-') strcat(prompt, " ");
                i++;
            }
            i--;
        } else {
            printf("WARNING: unknown argument '%s' ignored\n", argv[i]);
        }
    }

    Transformer transformer;
    build_transformer(&transformer, checkpoint_path);
    if (steps == 0 || steps > transformer.config.seq_len) steps = transformer.config.seq_len;

    Tokenizer tokenizer;
    build_tokenizer(&tokenizer, transformer.config.vocab_size);

    Sampler sampler;
    build_sampler(&sampler, transformer.config.vocab_size, temperature, topp, 12345ULL);

    generate(&transformer, &tokenizer, &sampler, prompt, steps);

    free_sampler(&sampler);
    free_tokenizer(&tokenizer);
    free_transformer(&transformer);
    
    // Print benchmark report
    g_bench.program_end = gettime();
    bench_print_report();
    
    return 0;
}
