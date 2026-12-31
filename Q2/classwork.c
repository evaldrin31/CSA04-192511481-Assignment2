/* the scheduling problems solved in class, checked by a program
   Vino Aldrin E, 192511481 */
#include <stdio.h>
#include <string.h>
enum {FCFS, SJF, SRTF};
void solve(const char *title, int n, const int at[], const int bt[], int how) {
    int left[10], ct[10], t = 0, done = 0, cur = -1, last = -2, tat = 0, wt = 0;
    memcpy(left, bt, n * sizeof(int));
    printf("%s\n  Gantt:", title);
    while (done < n) {
        if (cur < 0 || how == SRTF)               /* only SRTF may stop a running process */
            for (int i = 0; i < n; i++) {
                if (!left[i] || at[i] > t) continue;
                if (cur < 0) cur = i;
                else if (how == FCFS ? at[i] < at[cur] : left[i] < left[cur]) cur = i;
                else if (how == SJF && left[i] == left[cur] && at[i] < at[cur]) cur = i;
            }
        if (cur != last) {
            if (cur < 0) printf(" %d [idle]", t);
            else printf(" %d [P%d]", t, cur + 1);
            last = cur;
        }
        t++;
        if (cur >= 0 && !--left[cur]) { ct[cur] = t; done++; cur = -1; }
    }
    printf(" %d\n  CT / TAT / WT:", t);
    for (int i = 0; i < n; i++) {
        printf("  P%d %d/%d/%d", i + 1, ct[i], ct[i] - at[i], ct[i] - at[i] - bt[i]);
        tat += ct[i] - at[i];
        wt += ct[i] - at[i] - bt[i];
    }
    printf("\n  average TAT %.2f, average WT %.2f\n\n", (double)tat / n, (double)wt / n);
}
int main(void) {
    int a1[] = {3, 5, 0, 5, 4}, b1[] = {4, 3, 2, 1, 3}, a2[] = {3, 1, 4, 0, 2}, b2[] = {1, 4, 2, 6, 3};
    int a3[] = {0, 1, 2, 3}, b3[] = {8, 4, 9, 5}, a4[] = {0, 0, 2, 5}, b4[] = {7, 4, 10, 2};
    solve("Problem 1, FCFS", 5, a1, b1, FCFS);
    solve("Problem 2, SJF non-preemptive", 5, a2, b2, SJF);
    solve("Problem 2, SJF preemptive (SRTF)", 5, a2, b2, SRTF);
    solve("Problem 3, SJF non-preemptive", 4, a3, b3, SJF);
    solve("Problem 3, SJF preemptive (SRTF)", 4, a3, b3, SRTF);
    solve("Problem 4, SJF preemptive (SRTF)", 4, a4, b4, SRTF);
    return 0;
}
