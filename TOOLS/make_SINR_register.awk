#!/usr/bin/awk -f

BEGIN {
    i = 0
}

/^PHY_RX/ {
    if ($5 == 2) {
        sinr[i] = $11
        time[i] = $21
        i++
    }
}

END {
    for (n = 0; n < i; n++) {
        printf("%.9f, %.9f\n", sinr[n], time[n]);
    }
}