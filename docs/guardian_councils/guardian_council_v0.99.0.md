# Guardian Council v0.99.0 - Email Delivery

## Modules
sendgrid_gw, mailgun_gw, postmark_gw, mailchimp_gw, sparkpost_gw, amazon_ses_gw, sendinblue_gw

## Council
- **Architect**: Same single .h/.c layout, fixed arrays, typed counters. Yes.
- **Sentinel**: Diversify gate shapes — quota cap, batch size cap, template token bitmap, subscriber range, substitution depth cap, domain length pin, sender length pin. Yes.
- **Scholar**: Audit collisions: sgg owned by spark_streaming, mlg owned by milvus, pmg owned by podman → sendgrid→sndg, mailgun→mlng, postmark→pmkg. Yes.
- **Engineer**: Reuse Scoop LLVM clang + extract_srcs.awk pipeline; +35 tests expected. Yes.
- **Pathfinder**: Nominate v1.0.0 → SMS/Voice (twilio_gw, vonage_gw, plivo_gw, telnyx_gw, bandwidth_gw, messagebird_gw, signalwire_gw). Milestone tier — 1.0 cut.

## Vote
5/5 ship. Pivots: sgg→sndg, mlg→mlng, pmg→pmkg.
