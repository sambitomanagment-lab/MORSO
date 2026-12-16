let last=performance.now(),sdt=1/60,due=0;
function frame(now){requestAnimationFrame(frame);if(document.hidden||frozen)return;const per=period();if(per){if(now<due-3)return;due=Math.max(due+per,now-per*.5)}
  const e=Math.max(0,now-last);last=now;if(e<400)adapt(e,now);
