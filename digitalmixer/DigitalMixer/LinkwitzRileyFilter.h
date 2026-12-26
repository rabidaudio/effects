#pragma once

#include "fp8q24.h"
#include "SecondOrderFilter.h"

// LR2 is two cascaded 1st order filters, or eqivalently
// 1 second-order filter at Q=0.5. To correct for the phase
// shift, one of the sides must be inverted.
class LinkwitzRiley2Filter {
    private:
        SecondOrderFilter lp_, hp_;

    public:
        LinkwitzRiley2Filter() {
            lp_.setFilterType(LOW_PASS);
            lp_.setQ(FPT_ONE_HALF);
            hp_.setFilterType(HIGH_PASS);
            hp_.setQ(FPT_ONE_HALF);
        }

        void setCutoff(fp8q24_t cutoff) {
            lp_.setCutoff(cutoff);
            hp_.setCutoff(cutoff);
        }

        fp8q24_t processLow(fp8q24_t x) {
            return lp_.process(x);
        }

        fp8q24_t processHigh(fp8q24_t x) {
            return -(hp_.process(x));
        }
};

// LR4 is two cascaded 2nd order butterworth filters.
// They are 360 degrees out of phase (i.e. in phase but
// the lowpass side is delayed one period)
class LinkwitzRiley4Filter {
    private:
        // TODO: could share coefficents between cascaded filters
        SecondOrderFilter lp1_, lp2_, hp1_, hp2_;

    public:
        LinkwitzRiley4Filter() {
            lp1_.setFilterType(LOW_PASS);
            lp2_.setFilterType(LOW_PASS);
            hp1_.setFilterType(HIGH_PASS);
            hp2_.setFilterType(HIGH_PASS);
            // default Q=0.707
        }

        void setCutoff(fp8q24_t cutoff) {
            lp1_.setCutoff(cutoff);
            lp2_.setCutoff(cutoff);
            hp1_.setCutoff(cutoff);
            hp2_.setCutoff(cutoff);
        }

        fp8q24_t processLow(fp8q24_t x) {
            return lp2_.process(lp1_.process(x));
        }

        fp8q24_t processHigh(fp8q24_t x) {
            return hp2_.process(hp1_.process(x));
        }
};
