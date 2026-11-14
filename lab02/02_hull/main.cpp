#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include <vector>
#include <omp.h>

using namespace std;

struct Point
{
    double x, y;
};

bool compare(const Point &a, const Point &b)
{
    if (a.x != b.x)
        return a.x < b.x;
    return a.y < b.y;
}

double cross(const Point &a, const Point &b, const Point &c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

double dist2(const Point &a, const Point &b)
{
    return (a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y);
}

typedef vector<Point> Hull;

int nxt(int i, int n)
{
    return i + 1 == n ? 0 : i + 1;
}
int prv(int i, int n)
{
    return i == 0 ? n - 1 : i - 1;
}

Hull merge_hulls(const Hull &A, const Hull &B)
{
    int na = A.size(), nb = B.size();

    int a0 = 0, b0 = 0;
    for (int i = 1; i < na; i++)
        if (compare(A[a0], A[i]))
            a0 = i;
    for (int i = 1; i < nb; i++)
        if (compare(B[i], B[b0]))
            b0 = i;

    // Up upper line
    int a = a0, b = b0;
    bool changed = true;
    while (changed)
    {
        changed = false;

        // Move a to left
        while (true)
        {
            int c = nxt(a, na);
            double t = cross(A[a], B[b], A[c]);
            if (t > 0 || (t == 0 && dist2(B[b], A[c]) > dist2(B[b], A[a])))
            {
                a = c;
                changed = true;
            }
            else
                break;
        }

        // Move b to right
        while (true)
        {
            int c = prv(b, nb);
            double t = cross(A[a], B[b], B[c]);
            if (t > 0 || (t == 0 && dist2(A[a], B[c]) > dist2(A[a], B[b])))
            {
                b = c;
                changed = true;
            }
            else
                break;
        }
    }
    int a_top = a, b_top = b;

    // Down lower line
    a = a0;
    b = b0;
    changed = true;
    while (changed)
    {
        changed = false;

        while (true)
        {
            int c = prv(a, na);
            double t = cross(A[a], B[b], A[c]);
            if (t < 0 || (t == 0 && dist2(B[b], A[c]) > dist2(B[b], A[a])))
            {
                a = c;
                changed = true;
            }
            else
                break;
        }

        while (true)
        {
            int c = nxt(b, nb);
            double t = cross(A[a], B[b], B[c]);
            if (t < 0 || (t == 0 && dist2(A[a], B[c]) > dist2(A[a], B[b])))
            {
                b = c;
                changed = true;
            }
            else
                break;
        }
    }
    int a_bot = a, b_bot = b;

    Hull result;
    result.reserve(na + nb);
    for (int i = b_bot;; i = nxt(i, nb))
    {
        result.push_back(B[i]);
        if (i == b_top)
            break;
    }
    for (int i = a_top;; i = nxt(i, na))
    {
        result.push_back(A[i]);
        if (i == a_bot)
            break;
    }
    return result;
}

Hull solve(const vector<Point> &points, int begin, int end,
           bool parallel, int depth)
{
    int count = end - begin;

    if (count == 1)
        return Hull{points[begin]};
    if (count == 2)
        return Hull{points[begin], points[begin + 1]};

    int middle = begin + count / 2;
    Hull left, right;

    if (parallel && depth > 0 && count >= 10000)
    {
#pragma omp task shared(left, points) firstprivate(begin, middle, depth)
        {
            left = solve(points, begin, middle, true, depth - 1);
        }
#pragma omp task shared(right, points) firstprivate(middle, end, depth)
        {
            right = solve(points, middle, end, true, depth - 1);
        }
#pragma omp taskwait
    }
    else
    {
        left = solve(points, begin, middle, false, 0);
        right = solve(points, middle, end, false, 0);
    }

    return merge_hulls(left, right);
}

int main(int argc, char **argv)
{
    bool parallel = strcmp(argv[1], "omp") == 0;
    int threads = atoi(argv[2]);

    int n;
    if (scanf("%d", &n) != 1 || n <= 0 || n > 100000000)
    {
        fprintf(stderr, "N must be between 1 and 100000000\n");
        return 1;
    }

    vector<Point> points(n);
    for (int i = 0; i < n; i++)
    {
        if (scanf("%lf %lf", &points[i].x, &points[i].y) != 2)
        {
            fprintf(stderr, "Invalid point\n");
            return 1;
        }
    }

    omp_set_dynamic(0);
    int actual_threads = 1;
    Hull hull;
    double start = omp_get_wtime();

    sort(points.begin(), points.end(), compare);

    if (parallel)
    {
#pragma omp parallel num_threads(threads)
        {
#pragma omp single
            {
                actual_threads = omp_get_num_threads();
                int depth = 0;
                long long tasks = 1;
                while (tasks < 4LL * actual_threads)
                {
                    tasks *= 2;
                    depth++;
                }
                hull = solve(points, 0, n, true, depth);
            }
        }
    }
    else
    {
        hull = solve(points, 0, n, false, 0);
    }

    double seconds = omp_get_wtime() - start;

    printf("%d\n", (int)hull.size());
    for (const Point &p : hull)
        printf("%.17g %.17g\n", p.x, p.y);

    fprintf(stderr, "%s,%d,%d,%.9f\n", argv[1], n, actual_threads, seconds);
    return 0;
}
